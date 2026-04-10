typedef struct CodexOpenPathSeedData
{
    int first_line_id;
    int first_arc_id;
    double first_line_length;
    double first_arc_radius;
    double first_line_start_x;
    double first_line_start_y;
    double first_line_end_x;
    double first_line_end_y;
    double first_arc_center_x;
    double first_arc_center_y;
} CodexOpenPathSeedData;

/*
 * Canonical open-path sketch pipeline for current-model sketch sections:
 * 1. add geometry entities to the feature-owned section
 * 2. add an explicit line-length dimension for the first driving line
 * 3. add location dimensions relative to projected sketch references
 * 4. run autodim
 * 5. run regenerate
 * 6. validate shape before write-back/redefine
 *
 * This is the currently validated path for open-path sketch creation.
 * Do not switch the mainline back to "manual dims + solve only" unless
 * it is revalidated in Creo with logs.
 */

static void CodexOpenPathSeedDataInit(CodexOpenPathSeedData *seed)
{
    if (seed == NULL)
    {
        return;
    }

    memset(seed, 0, sizeof(*seed));
    seed->first_line_id = -1;
    seed->first_arc_id = -1;
}

static void CodexOpenPathSeedDataAddLine(
    CodexOpenPathSeedData *seed,
    int entity_id,
    double x1,
    double y1,
    double x2,
    double y2)
{
    if (seed == NULL || entity_id < 0 || seed->first_line_id >= 0)
    {
        return;
    }

    seed->first_line_id = entity_id;
    seed->first_line_start_x = x1;
    seed->first_line_start_y = y1;
    seed->first_line_end_x = x2;
    seed->first_line_end_y = y2;
    seed->first_line_length = sqrt((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1));
}

static void CodexOpenPathSeedDataAddArc(
    CodexOpenPathSeedData *seed,
    int entity_id,
    double center_x,
    double center_y,
    double radius)
{
    if (seed == NULL || entity_id < 0 || seed->first_arc_id >= 0)
    {
        return;
    }

    seed->first_arc_id = entity_id;
    seed->first_arc_radius = radius;
    seed->first_arc_center_x = center_x;
    seed->first_arc_center_y = center_y;
}

static double CodexNormalizeAnglePositive(double angle)
{
    const double two_pi = 6.28318530717958647692;

    while (angle < 0.0)
    {
        angle += two_pi;
    }
    while (angle >= two_pi)
    {
        angle -= two_pi;
    }
    return angle;
}

static void CodexAdoptFirstArcStartFromFirstLineEnd(
    const CodexOpenPathSeedData *seed,
    Pro2dArcdef *arc)
{
    double start_angle;
    double end_angle;
    double delta_ccw;
    double delta_cw;

    if (seed == NULL || arc == NULL || seed->first_line_id < 0)
    {
        return;
    }

    start_angle = atan2(
        seed->first_line_end_y - arc->center[1],
        seed->first_line_end_x - arc->center[0]);
    start_angle = CodexNormalizeAnglePositive(start_angle);
    end_angle = CodexNormalizeAnglePositive(arc->end_angle);

    delta_ccw = end_angle - start_angle;
    if (delta_ccw < 0.0)
    {
        delta_ccw += 6.28318530717958647692;
    }
    delta_cw = start_angle - end_angle;
    if (delta_cw < 0.0)
    {
        delta_cw += 6.28318530717958647692;
    }

    arc->start_angle = start_angle;
    if (delta_ccw <= delta_cw)
    {
        arc->end_angle = start_angle + delta_ccw;
    }
    else
    {
        arc->end_angle = start_angle - delta_cw;
    }
}

static ProError CodexAddOpenPathCoincidenceConstraint(
    ProSection section,
    const CodexOpenPathSeedData *seed,
    const char *stage_prefix)
{
    ProError status;
    ProSelection sels[2];
    Pro2dPnt line_end;
    Pro2dPnt arc_start;
    int constr_id = -1;
    char detail_line[192] = "";

    if (section == NULL || seed == NULL || seed->first_line_id < 0 || seed->first_arc_id < 0)
    {
        return PRO_TK_BAD_INPUTS;
    }

    line_end[0] = seed->first_line_end_x;
    line_end[1] = seed->first_line_end_y;
    arc_start[0] = seed->first_line_end_x;
    arc_start[1] = seed->first_line_end_y;

    memset(sels, 0, sizeof(sels));
    status = ProSectionEntityGetSelected(section, seed->first_line_id, PRO_ENT_END, line_end, PRO_VALUE_UNUSED, &sels[0]);
    CodexAppendStageStatus(detail_line, sizeof(detail_line), "add_manual_line_arc_same_point_line_sel", status);
    CodexCheckpointDebug(detail_line);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSectionEntityGetSelected(section, seed->first_arc_id, PRO_ENT_END, arc_start, PRO_VALUE_UNUSED, &sels[1]);
    CodexAppendStageStatus(detail_line, sizeof(detail_line), "add_manual_line_arc_same_point_arc_sel", status);
    CodexCheckpointDebug(detail_line);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSectionConstraintCreate(section, sels, 2, PRO_CONSTRAINT_SAME_POINT, &constr_id);
    CodexAppendStageStatus(detail_line, sizeof(detail_line), "add_manual_line_arc_same_point_constraint", status);
    CodexCheckpointDebug(detail_line);
    if (status == PRO_TK_NO_ERROR)
    {
        snprintf(detail_line, sizeof(detail_line), "%s_same_point_constraint_id=%d", stage_prefix, constr_id);
        CodexAppendDebugFile(detail_line);
    }
    return status;
}

static ProError CodexFinalizeOpenPathSectionWithTrace(
    const char *stage_prefix,
    ProSection section,
    char *last_step,
    size_t last_step_size)
{
    ProError status;
    ProWSecerror sec_errors = NULL;
    ProSectionShape shape = PRO_SECSHAPE_EMPTY;
    ProMatrix section_location;
    char stage_name[96];
    char detail_line[192];

    status = ProSectionLocationGet(section, section_location);
    snprintf(stage_name, sizeof(stage_name), "%s_section_location", stage_prefix);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);

    snprintf(stage_name, sizeof(stage_name), "%s_set_section_epsilon", stage_prefix);
    status = ProSectionEpsilonSet(section, 0.1);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSecerrorAlloc(&sec_errors);
    if (status != PRO_TK_NO_ERROR)
    {
        snprintf(stage_name, sizeof(stage_name), "%s_alloc_sec_errors", stage_prefix);
        CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
        return status;
    }
    snprintf(stage_name, sizeof(stage_name), "%s_alloc_sec_errors", stage_prefix);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);

    snprintf(stage_name, sizeof(stage_name), "%s_solve_section", stage_prefix);
    status = ProSectionSolve(section, &sec_errors);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexLogSectionErrors(stage_prefix, "solve", sec_errors);
        ProSecerrorFree(&sec_errors);
        return status;
    }
    ProSecerrorFree(&sec_errors);
    sec_errors = NULL;

    status = ProSecerrorAlloc(&sec_errors);
    snprintf(stage_name, sizeof(stage_name), "%s_realloc_sec_errors", stage_prefix);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    snprintf(stage_name, sizeof(stage_name), "%s_regenerate_section", stage_prefix);
    status = ProSectionRegenerate(section, &sec_errors);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexLogSectionErrors(stage_prefix, "regenerate", sec_errors);
    }
    ProSecerrorFree(&sec_errors);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSectionShapeGet(section, &shape);
    snprintf(stage_name, sizeof(stage_name), "%s_validate_shape", stage_prefix);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    if (shape == PRO_SECSHAPE_EMPTY)
    {
        snprintf(detail_line, sizeof(detail_line), "%s_validate_shape_result=EMPTY", stage_prefix);
        CodexAppendDebugFile(detail_line);
        return PRO_TK_GENERAL_ERROR;
    }

    snprintf(detail_line, sizeof(detail_line), "%s_validate_shape_result=%d_ALLOW_OPEN", stage_prefix, (int)shape);
    CodexAppendDebugFile(detail_line);
    return PRO_TK_NO_ERROR;
}

static ProError CodexFinalizeOpenPathSectionRegenerateOnlyWithTrace(
    const char *stage_prefix,
    ProSection section,
    char *last_step,
    size_t last_step_size)
{
    ProError status;
    ProWSecerror sec_errors = NULL;
    ProSectionShape shape = PRO_SECSHAPE_EMPTY;
    char stage_name[96];
    char detail_line[192];

    snprintf(stage_name, sizeof(stage_name), "%s_set_section_epsilon", stage_prefix);
    status = ProSectionEpsilonSet(section, 0.1);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSecerrorAlloc(&sec_errors);
    snprintf(stage_name, sizeof(stage_name), "%s_alloc_sec_errors", stage_prefix);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    snprintf(stage_name, sizeof(stage_name), "%s_regenerate_section", stage_prefix);
    status = ProSectionRegenerate(section, &sec_errors);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexLogSectionErrors(stage_prefix, "regenerate", sec_errors);
        ProSecerrorFree(&sec_errors);
        return status;
    }
    ProSecerrorFree(&sec_errors);

    status = ProSectionShapeGet(section, &shape);
    snprintf(stage_name, sizeof(stage_name), "%s_validate_shape", stage_prefix);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    if (shape == PRO_SECSHAPE_EMPTY)
    {
        snprintf(detail_line, sizeof(detail_line), "%s_validate_shape_result=EMPTY", stage_prefix);
        CodexAppendDebugFile(detail_line);
        return PRO_TK_GENERAL_ERROR;
    }

    snprintf(detail_line, sizeof(detail_line), "%s_validate_shape_result=%d_ALLOW_OPEN", stage_prefix, (int)shape);
    CodexAppendDebugFile(detail_line);
    return PRO_TK_NO_ERROR;
}

static ProError CodexFinalizeOpenPathSectionAutodimWithTrace(
    const char *stage_prefix,
    ProSection section,
    char *last_step,
    size_t last_step_size)
{
    ProError status;
    ProWSecerror sec_errors = NULL;
    ProSectionShape shape = PRO_SECSHAPE_EMPTY;
    char stage_name[96];
    char detail_line[192];

    snprintf(stage_name, sizeof(stage_name), "%s_set_section_epsilon", stage_prefix);
    status = ProSectionEpsilonSet(section, 1.0e-9);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSecerrorAlloc(&sec_errors);
    snprintf(stage_name, sizeof(stage_name), "%s_alloc_sec_errors", stage_prefix);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    snprintf(stage_name, sizeof(stage_name), "%s_autodim_section", stage_prefix);
    status = ProSectionAutodim(section, &sec_errors);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexLogSectionErrors(stage_prefix, "autodim", sec_errors);
        ProSecerrorFree(&sec_errors);
        return status;
    }
    ProSecerrorFree(&sec_errors);
    sec_errors = NULL;

    status = ProSecerrorAlloc(&sec_errors);
    snprintf(stage_name, sizeof(stage_name), "%s_realloc_sec_errors", stage_prefix);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    snprintf(stage_name, sizeof(stage_name), "%s_regenerate_section", stage_prefix);
    status = ProSectionRegenerate(section, &sec_errors);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexLogSectionErrors(stage_prefix, "regenerate", sec_errors);
        ProSecerrorFree(&sec_errors);
        return status;
    }
    ProSecerrorFree(&sec_errors);

    status = ProSectionShapeGet(section, &shape);
    snprintf(stage_name, sizeof(stage_name), "%s_validate_shape", stage_prefix);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    if (shape == PRO_SECSHAPE_EMPTY)
    {
        snprintf(detail_line, sizeof(detail_line), "%s_validate_shape_result=EMPTY", stage_prefix);
        CodexAppendDebugFile(detail_line);
        return PRO_TK_GENERAL_ERROR;
    }

    snprintf(detail_line, sizeof(detail_line), "%s_validate_shape_result=%d_ALLOW_OPEN", stage_prefix, (int)shape);
    CodexAppendDebugFile(detail_line);
    return PRO_TK_NO_ERROR;
}

static ProError CodexAddOpenPathSweepSpineDimensions(
    ProSection section,
    const CodexOpenPathSeedData *seed,
    const char *stage_prefix)
{
    ProError status;
    Pro2dPnt dim_point;
    ProSectionPointType pnt_types[2] = {PRO_ENT_START, PRO_ENT_END};
    int entity_ids[2];
    int dim_id = -1;
    char detail_line[192] = "";

    if (section == NULL || seed == NULL || seed->first_line_id < 0)
    {
        return PRO_TK_BAD_INPUTS;
    }

    entity_ids[0] = seed->first_line_id;
    entity_ids[1] = seed->first_line_id;

    dim_point[0] = (seed->first_line_start_x + seed->first_line_end_x) / 2.0;
    dim_point[1] = seed->first_line_start_y - 0.8;
    status = ProSecdimCreate(section, entity_ids, pnt_types, 2, PRO_TK_DIM_PNT_PNT_HORIZ, dim_point, &dim_id);
    CodexAppendStageStatus(detail_line, sizeof(detail_line), "add_spine_horiz_dim", status);
    CodexCheckpointDebug(detail_line);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    dim_point[0] = seed->first_line_end_x + 0.8;
    dim_point[1] = (seed->first_line_start_y + seed->first_line_end_y) / 2.0;
    status = ProSecdimCreate(section, entity_ids, pnt_types, 2, PRO_TK_DIM_PNT_PNT_VERT, dim_point, &dim_id);
    CodexAppendStageStatus(detail_line, sizeof(detail_line), "add_spine_vert_dim", status);
    CodexCheckpointDebug(detail_line);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    snprintf(detail_line, sizeof(detail_line), "%s_spine_dims_added=2", stage_prefix);
    CodexAppendDebugFile(detail_line);
    return PRO_TK_NO_ERROR;
}

static ProError CodexPopulateOpenPathSectionOfficial(
    ProSection section,
    const CodexRevolveSectionProfile *source_section,
    const char *stage_prefix,
    double x_shift,
    double y_shift,
    int first_line_only,
    char *last_step,
    size_t last_step_size)
{
    ProError status = PRO_TK_NO_ERROR;
    int entity_index;
    int first_line_added = 0;
    int stage_first_line_only = 0;
    CodexOpenPathSeedData seed;
    double section_epsilon = 1.0e-9;

    if (section == NULL || source_section == NULL || stage_prefix == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    CodexOpenPathSeedDataInit(&seed);
    stage_first_line_only = 0;

    for (entity_index = 0; entity_index < source_section->entity_count && status == PRO_TK_NO_ERROR; ++entity_index)
    {
        const CodexRevolveSectionEntity *entity = &source_section->entities[entity_index];
        int entity_id = -1;

        if (entity->projection == 1)
        {
            continue;
        }

        if (entity->kind == CODEX_REVOLVE_ENTITY_LINE || entity->kind == CODEX_REVOLVE_ENTITY_CENTERLINE)
        {
            Pro2dLinedef line;
            double x1;
            double y1;
            double x2;
            double y2;
            double len;
            char geom_line[256];
            if (first_line_only && first_line_added)
            {
                continue;
            }
            memset(&line, 0, sizeof(line));
            line.type = (entity->kind == CODEX_REVOLVE_ENTITY_CENTERLINE) ? PRO_2D_CENTER_LINE : PRO_2D_LINE;
            x1 = entity->x1 + x_shift;
            y1 = entity->y1 + y_shift;
            x2 = entity->x2 + x_shift;
            y2 = entity->y2 + y_shift;
            line.end1[0] = x1;
            line.end1[1] = y1;
            line.end2[0] = x2;
            line.end2[1] = y2;
            len = sqrt((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1));
            snprintf(
                geom_line,
                sizeof(geom_line),
                "%s_line_section_coords=(%.12f,%.12f)->(%.12f,%.12f);len=%.12e",
                stage_prefix,
                x1,
                y1,
                x2,
                y2,
                len);
            CodexAppendDebugFile(geom_line);
            if (len <= section_epsilon)
            {
                snprintf(
                    geom_line,
                    sizeof(geom_line),
                    "%s_line_degenerate_vs_epsilon=len=%.12e;epsilon=%.12e",
                    stage_prefix,
                    len,
                    section_epsilon);
                CodexAppendDebugFile(geom_line);
                return PRO_TK_GENERAL_ERROR;
            }
            status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
            if (status == PRO_TK_NO_ERROR)
            {
                CodexOpenPathSeedDataAddLine(
                    &seed,
                    entity_id,
                    x1,
                    y1,
                    x2,
                    y2);
                first_line_added = 1;
                if (first_line_only || stage_first_line_only)
                {
                    CodexAppendDebugFile(stage_first_line_only ? "open_path_official_mode=stage_first_line_only" : "open_path_official_mode=first_line_only");
                }
                if (first_line_only || stage_first_line_only)
                {
                    break;
                }
            }
        }
        else if (entity->kind == CODEX_REVOLVE_ENTITY_ARC)
        {
            Pro2dArcdef arc;
            if (first_line_only || stage_first_line_only)
            {
                continue;
            }
            memset(&arc, 0, sizeof(arc));
            arc.type = PRO_2D_ARC;
            arc.center[0] = entity->center_x + x_shift;
            arc.center[1] = entity->center_y + y_shift;
            arc.radius = entity->radius;
            arc.start_angle = entity->start_angle;
            arc.end_angle = entity->end_angle;
            CodexAdoptFirstArcStartFromFirstLineEnd(&seed, &arc);
            {
                char geom_line[256];
                snprintf(
                    geom_line,
                    sizeof(geom_line),
                    "%s_arc_section_coords=center(%.12f,%.12f);r=%.12f;angles=(%.6f,%.6f)",
                    stage_prefix,
                    arc.center[0],
                    arc.center[1],
                    arc.radius,
                    arc.start_angle,
                    arc.end_angle);
                CodexAppendDebugFile(geom_line);
            }
            status = ProSectionEntityAdd(section, (Pro2dEntdef *)&arc, &entity_id);
            if (status == PRO_TK_NO_ERROR)
            {
                CodexOpenPathSeedDataAddArc(
                    &seed,
                    entity_id,
                    entity->center_x + x_shift,
                    entity->center_y + y_shift,
                    entity->radius);
            }
        }
        else
        {
            status = PRO_TK_NOT_IMPLEMENTED;
        }
    }

    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexAddOpenPathLocationDimensions(section, &seed, stage_prefix);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    return CodexFinalizeOpenPathSectionAutodimWithTrace(stage_prefix, section, last_step, last_step_size);
}

static ProError CodexCreateIndependentOpenSectionModel(
    const CodexRevolveSectionProfile *source_section,
    const wchar_t *section_name,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status = PRO_TK_NO_ERROR;
    ProSection section = NULL;
    ProWSecerror errors = NULL;
    CodexOpenPathSeedData seed;
    int entity_index;
    char stage_log[1024] = "";

    if (source_section == NULL || section_name == NULL || section_name[0] == L'\0')
    {
        return PRO_TK_BAD_INPUTS;
    }

    CodexOpenPathSeedDataInit(&seed);

    status = ProSection2DAlloc(&section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "independent_open_section_alloc", status);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSectionNameSet(section, (wchar_t *)section_name);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "independent_open_section_name", status);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSectionEpsilonSet(section, 1.0e-9);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "independent_open_section_epsilon", status);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    for (entity_index = 0; entity_index < source_section->entity_count && status == PRO_TK_NO_ERROR; ++entity_index)
    {
        const CodexRevolveSectionEntity *entity = &source_section->entities[entity_index];
        int entity_id = -1;

        if (entity->projection == 1)
        {
            continue;
        }

        if (entity->kind == CODEX_REVOLVE_ENTITY_LINE || entity->kind == CODEX_REVOLVE_ENTITY_CENTERLINE)
        {
            Pro2dLinedef line;
            memset(&line, 0, sizeof(line));
            line.type = (entity->kind == CODEX_REVOLVE_ENTITY_CENTERLINE) ? PRO_2D_CENTER_LINE : PRO_2D_LINE;
            line.end1[0] = entity->x1;
            line.end1[1] = entity->y1;
            line.end2[0] = entity->x2;
            line.end2[1] = entity->y2;
            status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
            if (status == PRO_TK_NO_ERROR)
            {
                CodexOpenPathSeedDataAddLine(&seed, entity_id, entity->x1, entity->y1, entity->x2, entity->y2);
            }
        }
        else if (entity->kind == CODEX_REVOLVE_ENTITY_ARC)
        {
            Pro2dArcdef arc;
            memset(&arc, 0, sizeof(arc));
            arc.type = PRO_2D_ARC;
            arc.center[0] = entity->center_x;
            arc.center[1] = entity->center_y;
            arc.radius = entity->radius;
            arc.start_angle = entity->start_angle;
            arc.end_angle = entity->end_angle;
            CodexAdoptFirstArcStartFromFirstLineEnd(&seed, &arc);
            status = ProSectionEntityAdd(section, (Pro2dEntdef *)&arc, &entity_id);
            if (status == PRO_TK_NO_ERROR)
            {
                CodexOpenPathSeedDataAddArc(&seed, entity_id, entity->center_x, entity->center_y, entity->radius);
            }
        }
        else
        {
            status = PRO_TK_NOT_IMPLEMENTED;
        }
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "independent_open_section_entities", status);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexAddOpenPathLocationDimensions(section, &seed, "independent_open_section");
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "independent_open_section_dims", status);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFinalizeOpenPathSectionAutodimWithTrace("independent_open_section", section, stage_log, sizeof(stage_log));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlSave((ProMdl)section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "independent_open_section_save", status);

cleanup:
    if (errors != NULL)
    {
        ProSecerrorFree(&errors);
    }
    if (section != NULL)
    {
        ProSectionFree(&section);
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", stage_log[0] != '\0' ? stage_log : "; no debug generated");
    }
    return status;
}

static ProError CodexAddOpenPathLocationDimensions(
    ProSection section,
    const CodexOpenPathSeedData *seed,
    const char *stage_prefix)
{
    ProError status;
    Pro2dEntdef *projected_entity = NULL;
    Pro2dPnt dim_point;
    ProSectionPointType pnt_types[2];
    int entity_ids[2];
    int dim_id = -1;
    int manual_dim_count = 0;
    int runtime_has_x = 0;
    int runtime_has_y = 0;
    double runtime_anchor_x = 0.0;
    double runtime_anchor_y = 0.0;
    double runtime_center_x = 0.0;
    double runtime_center_y = 0.0;
    int runtime_has_center = 0;
    int proj_index;
    char detail_line[192] = "";

    if (section == NULL || seed == NULL || seed->first_line_id < 0)
    {
        return PRO_TK_BAD_INPUTS;
    }

    if (g_codex_open_path_projection_context_enabled)
    {
        for (proj_index = 0; proj_index < 2; ++proj_index)
        {
            int proj_id = g_codex_open_path_projected_ref_ids[proj_index];
            if (proj_id < 0)
            {
                continue;
            }
            projected_entity = NULL;
            if (ProSectionEntityGet(section, proj_id, &projected_entity) != PRO_TK_NO_ERROR || projected_entity == NULL)
            {
                continue;
            }
            if (projected_entity->type == PRO_2D_LINE || projected_entity->type == PRO_2D_CENTER_LINE)
            {
                Pro2dLinedef *line = (Pro2dLinedef *)projected_entity;
                if (!runtime_has_x && fabs(line->end1[0] - line->end2[0]) <= 1.0e-6)
                {
                    runtime_anchor_x = line->end1[0];
                    runtime_has_x = 1;
                    entity_ids[0] = proj_id;
                }
                if (!runtime_has_y && fabs(line->end1[1] - line->end2[1]) <= 1.0e-6)
                {
                    runtime_anchor_y = line->end1[1];
                    runtime_has_y = 1;
                    entity_ids[1] = proj_id;
                }
            }
        }
    }

    if (runtime_has_x)
    {
        int dims[2];
        ProSectionPointType types[2];
        dims[0] = entity_ids[0];
        dims[1] = seed->first_line_id;
        types[0] = PRO_ENT_CENTER;
        types[1] = PRO_ENT_START;
        dim_point[0] = (runtime_anchor_x + seed->first_line_start_x) / 2.0;
        dim_point[1] = seed->first_line_start_y;
        status = ProSecdimCreate(section, dims, types, 2, PRO_TK_DIM_PNT_PNT_HORIZ, dim_point, &dim_id);
        CodexAppendStageStatus(detail_line, sizeof(detail_line), "add_manual_start_coord_horiz_dim", status);
        CodexCheckpointDebug(detail_line);
        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }
        ++manual_dim_count;
    }

    if (runtime_has_y)
    {
        int dims[2];
        ProSectionPointType types[2];
        dims[0] = entity_ids[1];
        dims[1] = seed->first_line_id;
        types[0] = PRO_ENT_CENTER;
        types[1] = PRO_ENT_START;
        dim_point[0] = seed->first_line_start_x;
        dim_point[1] = (runtime_anchor_y + seed->first_line_start_y) / 2.0;
        status = ProSecdimCreate(section, dims, types, 2, PRO_TK_DIM_PNT_PNT_VERT, dim_point, &dim_id);
        CodexAppendStageStatus(detail_line, sizeof(detail_line), "add_manual_start_coord_vert_dim", status);
        CodexCheckpointDebug(detail_line);
        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }
        ++manual_dim_count;
    }

    if (manual_dim_count == 0)
    {
        CodexAppendDebugFile("open_path_no_runtime_coord_refs_for_start_point=1");
    }

    snprintf(detail_line, sizeof(detail_line), "%s_manual_dims_added=%d", stage_prefix, manual_dim_count);
    CodexAppendDebugFile(detail_line);
    return PRO_TK_NO_ERROR;
}
