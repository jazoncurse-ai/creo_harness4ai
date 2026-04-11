/*
 * Sweep and helical-cut execution adapters.
 *
 * Keep these feature-tree creators isolated from the large general feature
 * ops file so we can swap implementations without re-reading unrelated code.
 */

static ProError CodexCreateCurveDrivenSweepCutFromLoadedJson(
    ProSolid solid,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size);

static ProError CodexCreateMinimalHelicalCutFromLoadedJson(
    ProSolid solid,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size);

static ProError CodexBuildHelicalSectionShell(
    ProElement parent,
    ProElemId section_elem_id,
    ProSelection plane_sel,
    int view_dir,
    int orient_dir,
    ProSelection orient_ref_sel,
    ProElement *section_out);

static ProError CodexExtractHelicalSketchElementAndSection(
    ProElement tree,
    ProElemId section_elem_id,
    ProElement *sketch_element_out,
    ProSection *section_out,
    const char *log_prefix);

static ProError CodexPopulateHelicalPathSectionMinimal(
    ProSection section,
    char *debug_log,
    size_t debug_log_size);

static ProError CodexPopulateHelicalProfileTriangleMinimal(
    ProSection section,
    char *debug_log,
    size_t debug_log_size);

static ProError CodexValidateHelicalClosedProfileSection(
    ProSection section,
    const char *stage_prefix,
    char *debug_log,
    size_t debug_log_size);

static ProError CodexBuildHelicalFirstCreateMatrixRoot(
    ProElement *root_out,
    const wchar_t *feature_name,
    ProSelection plane_sel,
    ProSelection orient_ref_sel,
    ProReference axis_ref,
    double pitch,
    int include_hlswp_section,
    int include_std_section,
    int include_pitch_block);

static ProError CodexRunHelicalFirstCreateCase(
    ProSolid solid,
    ProSelection model_sel,
    ProSelection plane_sel,
    ProSelection orient_ref_sel,
    ProReference axis_ref,
    double pitch,
    const wchar_t *feature_name,
    const char *case_label,
    int include_hlswp_section,
    int include_std_section,
    int include_pitch_block);

static ProError CodexCreateMinimalSweepExperimentFromLoadedJson(
    ProSolid solid,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size);

static ProError CodexCreateHelicalSweepCutFromLoadedJson(
    ProSolid solid,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    char stage_log[512] = "";
    ProError status;

    CodexAppendDebugFile("mode=helical_sweep_cut_dispatch");
    status = CodexCreateMinimalHelicalCutFromLoadedJson(solid, out_errors, debug_log, debug_log_size);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_dispatch_minimal_cut", status);
    CodexCheckpointDebug(stage_log);
    return status;
}

static ProError CodexBuildHelicalSectionShell(
    ProElement parent,
    ProElemId section_elem_id,
    ProSelection plane_sel,
    int view_dir,
    int orient_dir,
    ProSelection orient_ref_sel,
    ProElement *section_out)
{
    ProError status = PRO_TK_NO_ERROR;
    ProElement section_elem = NULL;
    ProElement elem = NULL;
    ProElement setup_elem = NULL;

    if (parent == NULL || plane_sel == NULL || orient_ref_sel == NULL || section_out == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *section_out = NULL;

    status = ProElementAlloc(section_elem_id, &section_elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(parent, NULL, section_elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SEC_USE_SKETCH, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(section_elem, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &setup_elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(section_elem, NULL, setup_elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementSelection(PRO_E_STD_SEC_PLANE, plane_sel, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(setup_elem, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, view_dir, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(setup_elem, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, orient_dir, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(setup_elem, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementSelection(PRO_E_STD_SEC_PLANE_ORIENT_REF, orient_ref_sel, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(setup_elem, NULL, elem);

    if (status == PRO_TK_NO_ERROR) *section_out = section_elem;
    return status;
}

static ProError CodexExtractHelicalSketchElementAndSection(
    ProElement tree,
    ProElemId section_elem_id,
    ProElement *sketch_element_out,
    ProSection *section_out,
    const char *log_prefix)
{
    ProError status = PRO_TK_NO_ERROR;
    ProElempath path = NULL;
    ProElempathItem items[2];
    char line[256];

    if (tree == NULL || sketch_element_out == NULL || section_out == NULL) return PRO_TK_BAD_INPUTS;

    *sketch_element_out = NULL;
    *section_out = NULL;

    status = ProElempathAlloc(&path);
    if (status == PRO_TK_NO_ERROR)
    {
        items[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        items[0].path_item.elem_id = section_elem_id;
        items[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        items[1].path_item.elem_id = PRO_E_SKETCHER;
        status = ProElempathDataSet(path, items, 2);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(tree, path, sketch_element_out);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(*sketch_element_out, NULL, (ProAppData *)section_out);
    snprintf(line, sizeof(line), "%s=%d(%s);ptr=%p", log_prefix, (int)status, CodexErrorLabel(status), *section_out);
    CodexAppendDebugFile(line);
    if (path != NULL) ProElempathFree(&path);
    return status;
}

static ProError CodexPopulateHelicalPathSectionMinimal(
    ProSection section,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status = PRO_TK_NO_ERROR;
    int index;
    int entity_count = 0;
    char line[256];

    (void)debug_log;
    (void)debug_log_size;

    if (section == NULL) return PRO_TK_BAD_INPUTS;

    for (index = 0; index < g_codex_helical_sweep_profile.path_section.entity_count && status == PRO_TK_NO_ERROR; ++index)
    {
        const CodexHelicalSweepEntity *entity = &g_codex_helical_sweep_profile.path_section.entities[index];
        int entity_id = -1;

        if (entity->projection == 1) continue;

        if (entity->kind == CODEX_HLSWP_ENTITY_LINE || entity->kind == CODEX_HLSWP_ENTITY_CENTERLINE)
        {
            Pro2dLinedef line2d;
            memset(&line2d, 0, sizeof(line2d));
            line2d.type = (entity->kind == CODEX_HLSWP_ENTITY_CENTERLINE) ? PRO_2D_CENTER_LINE : PRO_2D_LINE;
            line2d.end1[0] = entity->x1;
            line2d.end1[1] = entity->y1;
            line2d.end2[0] = entity->x2;
            line2d.end2[1] = entity->y2;
            status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line2d, &entity_id);
            snprintf(line, sizeof(line), "helical_path_line_%d=(%.6f,%.6f)->(%.6f,%.6f);construction=0;projection=0;status=%d(%s)",
                entity_count + 1, entity->x1, entity->y1, entity->x2, entity->y2, (int)status, CodexErrorLabel(status));
            CodexAppendDebugFile(line);
            if (status == PRO_TK_NO_ERROR) ++entity_count;
        }
        else if (entity->kind == CODEX_HLSWP_ENTITY_ARC)
        {
            Pro2dArcdef arc2d;
            memset(&arc2d, 0, sizeof(arc2d));
            arc2d.type = PRO_2D_ARC;
            arc2d.center[0] = entity->center_x;
            arc2d.center[1] = entity->center_y;
            arc2d.radius = entity->radius;
            arc2d.start_angle = entity->start_angle;
            arc2d.end_angle = entity->end_angle;
            status = ProSectionEntityAdd(section, (Pro2dEntdef *)&arc2d, &entity_id);
            snprintf(line, sizeof(line), "helical_path_arc_%d=center(%.6f,%.6f);r=%.6f;angles=(%.6f,%.6f);construction=0;projection=0;status=%d(%s)",
                entity_count + 1, entity->center_x, entity->center_y, entity->radius, entity->start_angle, entity->end_angle, (int)status, CodexErrorLabel(status));
            CodexAppendDebugFile(line);
            if (status == PRO_TK_NO_ERROR) ++entity_count;
        }
    }

    snprintf(line, sizeof(line), "helical_path_entity_count=%d", entity_count);
    CodexAppendDebugFile(line);
    if (status != PRO_TK_NO_ERROR) return status;
    return CodexFinalizeOpenPathSectionRegenerateOnlyWithTrace("helical_path", section, line, sizeof(line));
}

static ProError CodexPopulateHelicalProfileTriangleMinimal(
    ProSection section,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status = PRO_TK_NO_ERROR;
    int index;
    int entity_count = 0;
    char line[256];

    (void)debug_log;
    (void)debug_log_size;

    if (section == NULL) return PRO_TK_BAD_INPUTS;

    for (index = 0; index < g_codex_helical_sweep_profile.profile_section.entity_count && status == PRO_TK_NO_ERROR; ++index)
    {
        const CodexHelicalSweepEntity *entity = &g_codex_helical_sweep_profile.profile_section.entities[index];
        int entity_id = -1;

        if (entity->projection == 1 || entity->kind != CODEX_HLSWP_ENTITY_LINE) continue;

        {
            Pro2dLinedef line2d;
            memset(&line2d, 0, sizeof(line2d));
            line2d.type = PRO_2D_LINE;
            line2d.end1[0] = entity->x1;
            line2d.end1[1] = entity->y1;
            line2d.end2[0] = entity->x2;
            line2d.end2[1] = entity->y2;
            status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line2d, &entity_id);
            snprintf(line, sizeof(line), "helical_profile_line_%d=(%.6f,%.6f)->(%.6f,%.6f);construction=0;projection=0;status=%d(%s)",
                entity_count + 1, entity->x1, entity->y1, entity->x2, entity->y2, (int)status, CodexErrorLabel(status));
            CodexAppendDebugFile(line);
            if (status == PRO_TK_NO_ERROR) ++entity_count;
        }
    }

    snprintf(line, sizeof(line), "helical_profile_entity_count=%d", entity_count);
    CodexAppendDebugFile(line);
    return status;
}

static ProError CodexValidateHelicalClosedProfileSection(
    ProSection section,
    const char *stage_prefix,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProWSecerror sec_errors = NULL;
    ProSectionShape shape = PRO_SECSHAPE_EMPTY;
    char line[256];

    (void)debug_log;
    (void)debug_log_size;

    if (section == NULL || stage_prefix == NULL) return PRO_TK_BAD_INPUTS;

    status = ProSectionEpsilonSet(section, 1.0e-5);
    snprintf(line, sizeof(line), "%s_set_section_epsilon=%d(%s)", stage_prefix, (int)status, CodexErrorLabel(status));
    CodexAppendDebugFile(line);
    if (status != PRO_TK_NO_ERROR) return status;

    status = ProSecerrorAlloc(&sec_errors);
    snprintf(line, sizeof(line), "%s_alloc_sec_errors=%d(%s)", stage_prefix, (int)status, CodexErrorLabel(status));
    CodexAppendDebugFile(line);
    if (status != PRO_TK_NO_ERROR) return status;

    status = ProSectionRegenerate(section, &sec_errors);
    snprintf(line, sizeof(line), "%s_regenerate=%d(%s)", stage_prefix, (int)status, CodexErrorLabel(status));
    CodexAppendDebugFile(line);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexLogSectionErrors(stage_prefix, "regenerate", sec_errors);
        ProSecerrorFree(&sec_errors);
        return status;
    }
    ProSecerrorFree(&sec_errors);

    status = ProSectionShapeGet(section, &shape);
    snprintf(line, sizeof(line), "%s_shape_get=%d(%s);shape=%d", stage_prefix, (int)status, CodexErrorLabel(status), (int)shape);
    CodexAppendDebugFile(line);
    if (status != PRO_TK_NO_ERROR) return status;

    if (shape != PRO_SECSHAPE_1_CLOSED_LOOP)
    {
        snprintf(line, sizeof(line), "%s_closed_loop=0", stage_prefix);
        CodexAppendDebugFile(line);
        return PRO_TK_GENERAL_ERROR;
    }

    snprintf(line, sizeof(line), "%s_closed_loop=1", stage_prefix);
    CodexAppendDebugFile(line);
    return PRO_TK_NO_ERROR;
}

static ProError CodexCreateMinimalHelicalCutFromLoadedJson(
    ProSolid solid,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status = PRO_TK_NO_ERROR;
    ProErrorlist errors;
    ProFeature feature;
    ProFeatureCreateOptions *opts = NULL;
    ProFeatureCreateOptions *redefine_opts = NULL;
    ProModelitem model_item;
    ProSelection model_sel = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProSelection axis_sel = NULL;
    ProElement root = NULL;
    ProElement elem = NULL;
    ProElement sketch_path_elem = NULL;
    ProElement sketch_profile_elem = NULL;
    ProElement created_tree = NULL;
    ProSection hlswp_section = NULL;
    ProSection std_section = NULL;
    ProAsmcomppath comp_path;
    ProReference axis_ref = NULL;
    wchar_t feature_name[PRO_NAME_SIZE];
    wchar_t place_plane_name[PRO_NAME_SIZE];
    wchar_t orient_plane_name[PRO_NAME_SIZE];
    int axis_feature_id = -1;
    char stage_log[4096] = "";

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&model_item, 0, sizeof(model_item));
    memset(&comp_path, 0, sizeof(comp_path));
    if (out_errors != NULL) memset(out_errors, 0, sizeof(*out_errors));

    ProStringToWstring(feature_name, "CDEX_MIN_HELICAL_CUT");
    ProStringToWstring(place_plane_name, "RIGHT");
    ProStringToWstring(orient_plane_name, "FRONT");
    CodexAppendDebugFile("mode=minimal_helical_cut");

    if (!g_codex_helical_sweep_loaded)
    {
        status = PRO_TK_BAD_CONTEXT;
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_json_not_loaded", status);
        goto cleanup;
    }

    status = CodexFindNamedSurfaceSelection(solid, place_plane_name, &place_plane_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_section_plane_selection", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = CodexFindNamedSurfaceSelection(solid, orient_plane_name, &orient_plane_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_orient_ref_selection", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = PRO_TK_E_NOT_FOUND;
    if (g_codex_last_helical_axis_feature_id > 0)
    {
        status = CodexFindAxisSelectionFromFeatureId(solid, g_codex_last_helical_axis_feature_id, &axis_sel);
        if (status == PRO_TK_NO_ERROR)
        {
            axis_feature_id = g_codex_last_helical_axis_feature_id;
            CodexAppendDebugFile("helical_axis_source=reuse_last_created");
        }
    }
    if (status != PRO_TK_NO_ERROR || axis_sel == NULL)
    {
        status = CodexCreateDatumAxisFromNamedPlanes(solid, place_plane_name, orient_plane_name, &axis_feature_id);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_create_axis_two_planes", status);
        CodexCheckpointDebug(stage_log);
        if (status != PRO_TK_NO_ERROR) goto cleanup;
        status = CodexFindAxisSelectionFromFeatureId(solid, axis_feature_id, &axis_sel);
        if (status == PRO_TK_NO_ERROR) CodexAppendDebugFile("helical_axis_source=create_right_front");
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_revolve_axis_selection", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(axis_sel, &axis_ref);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_revolve_axis_reference", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_PROTRUSION, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEATURE_FORM, PRO_SWEEP, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_FEATURE_NAME, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementWstringSet(elem, feature_name);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR)
    {
        ProElement hlswp_section_elem = NULL;
        ProElement hlswp_arr = NULL;
        ProElement hlswp_cmps = NULL;

        status = ProElementAlloc(PRO_E_HLSWP_SWP_SECTION, &hlswp_section_elem);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, hlswp_section_elem);
        if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_METHOD, PRO_SEC_SKETCH, &elem);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(hlswp_section_elem, NULL, elem);

        if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HLSWP_ARR, &hlswp_arr);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, hlswp_arr);
        if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HLSWP_CMPS, &hlswp_cmps);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(hlswp_arr, NULL, hlswp_cmps);
        if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HLSWP_PITCH_REF, &elem);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(hlswp_cmps, NULL, elem);
        if (status == PRO_TK_NO_ERROR) status = CodexElementDouble(PRO_E_HLSWP_PITCH_VAL, g_codex_helical_sweep_profile.pitch, &elem);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(hlswp_cmps, NULL, elem);
        if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_HLSWP_PITCH_REF_OPT, 0, &elem);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(hlswp_cmps, NULL, elem);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_REVOLVE_AXIS, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(elem, axis_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    CodexAppendDebugFile("helical_case_matrix=A_plus_pitch");
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_case_a_plus_pitch_root", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_case_a_plus_pitch_prepare_create", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_case_a_plus_pitch_create_incomplete", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR)
    {
        ProElement hlswp_sketch_element = NULL;
        ProSection hlswp_section = NULL;
        ProElement std_sketch_element = NULL;
        ProSection std_section = NULL;
        ProError probe_status;

        probe_status = ProFeatureElemtreeExtract(&feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_tree);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_case_a_plus_pitch_extract_tree", probe_status);
        CodexCheckpointDebug(stage_log);
        if (probe_status == PRO_TK_NO_ERROR)
        {
            probe_status = CodexExtractHelicalSketchElementAndSection(
                created_tree,
                PRO_E_HLSWP_SWP_SECTION,
                &hlswp_sketch_element,
                &hlswp_section,
                "helical_case_a_plus_pitch_hlswp_sketcher");
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_case_a_plus_pitch_probe_hlswp_section", probe_status);
            CodexCheckpointDebug(stage_log);

            probe_status = CodexExtractHelicalSketchElementAndSection(
                created_tree,
                PRO_E_STD_SECTION,
                &std_sketch_element,
                &std_section,
                "helical_case_a_plus_pitch_std_sketcher");
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_case_a_plus_pitch_probe_std_section", probe_status);
            CodexCheckpointDebug(stage_log);
        }
    }

cleanup:
    if (status != PRO_TK_NO_ERROR) CodexAppendFeatureErrors(stage_log, sizeof(stage_log), &errors);
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", stage_log[0] != '\0' ? stage_log : "; no debug generated");
    }
    if (redefine_opts != NULL) ProArrayFree((ProArray *)&redefine_opts);
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (created_tree != NULL) ProFeatureElemtreeFree(&feature, created_tree);
    if (root != NULL) ProElementFree(&root);
    if (axis_sel != NULL) ProSelectionFree(&axis_sel);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    return status;
}

static ProError CodexCreateMinimalSweepExperimentFromLoadedJson(
    ProSolid solid,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    char stage_log[256] = "";
    ProError status;

    CodexAppendDebugFile("mode=minimal_sweep_experiment_dispatch");
    status = CodexCreateCurveDrivenSweepCutFromLoadedJson(solid, out_errors, debug_log, debug_log_size);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "minimal_sweep_dispatch_curve_sweep_cut", status);
    CodexCheckpointDebug(stage_log);
    return status;
}

static ProError CodexCreateCurveDrivenSweepCutFromLoadedJson(
    ProSolid solid,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status = PRO_TK_NO_ERROR;
    ProErrorlist errors;
    ProFeature feature;
    ProFeatureCreateOptions *opts = NULL;
    ProFeatureCreateOptions *redefine_opts = NULL;
    ProModelitem model_item;
    ProSelection model_sel = NULL;
    ProSelection traj_sel = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProElement root = NULL;
    ProElement elem = NULL;
    ProElement frame_comp = NULL;
    ProElement frame_traj_arr = NULL;
    ProElement frame_traj = NULL;
    ProElement frame_traj_select = NULL;
    ProElement frame_curve_collection = NULL;
    ProElement frame_setup = NULL;
    ProElement profile_comp = NULL;
    ProElement profile_sec_type = NULL;
    ProElement profile_section = NULL;
    ProElement sweep_attr = NULL;
    ProElement created_elemtree = NULL;
    ProElement sketch_element = NULL;
    ProCollection traj_collection = NULL;
    ProCrvcollinstr traj_instr = NULL;
    ProReference traj_ref = NULL;
    ProElempath sketch_path = NULL;
    ProElempathItem sketch_path_items[3];
    ProSection section = NULL;
    ProAsmcomppath comp_path;
    wchar_t feature_name[PRO_NAME_SIZE];
    wchar_t place_plane_name[PRO_NAME_SIZE];
    wchar_t orient_plane_name[PRO_NAME_SIZE];
    int projected_ref_ids[2] = {-1, -1};
    ProSelection proj_refs[1] = {NULL};
    int first_line_id = -1;
    double first_start_x = 0.0;
    double first_start_y = 0.0;
    double first_line_length = 0.0;
    int entity_index;
    int orient_dir_value = PRO_SEC_ORIENT_DIR_UP;
    char stage_log[2048] = "";

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&model_item, 0, sizeof(model_item));
    memset(&comp_path, 0, sizeof(comp_path));
    if (out_errors != NULL) memset(out_errors, 0, sizeof(*out_errors));

    ProStringToWstring(feature_name, "CDEX_SPIRAL_SWEEP");
    ProStringToWstring(place_plane_name, "RIGHT");
    ProStringToWstring(orient_plane_name, "FRONT");

    CodexAppendDebugFile("mode=curve_driven_sweep_cut");

    if (g_codex_last_equation_curve_feature_id <= 0)
    {
        status = PRO_TK_E_NOT_FOUND;
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "sweep_find_equation_curve_feature", status);
        goto cleanup;
    }

    status = CodexFindCurveSelectionFromFeatureId(solid, g_codex_last_equation_curve_feature_id, &traj_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "sweep_find_equation_curve_feature", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFindNamedSurfaceSelection(solid, place_plane_name, &place_plane_sel);
    if (status == PRO_TK_NO_ERROR) status = CodexFindNamedSurfaceSelection(solid, orient_plane_name, &orient_plane_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "sweep_find_planes", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    orient_dir_value = CodexPlaceholderOrientDirChoose(place_plane_sel, orient_plane_sel);

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_PROTRUSION, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEATURE_FORM, PRO_SWEEP, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_SWEEP_TYPE, 128, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_FEATURE_NAME, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementWstringSet(elem, feature_name);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "sweep_root", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_SWEEP_FRAME_COMP, &frame_comp);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, frame_comp);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_FRM_OPT_TRAJ, &frame_traj_arr);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_comp, NULL, frame_traj_arr);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_OPT_TRAJ, &frame_traj);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_traj_arr, NULL, frame_traj);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_METHOD, PRO_SEC_SELECT, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_traj, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_SELECT, &frame_traj_select);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_traj, NULL, frame_traj_select);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_CURVE_COLLECTION_APPL, &frame_curve_collection);
    if (status == PRO_TK_NO_ERROR) status = ProCrvcollectionAlloc(&traj_collection);
    if (status == PRO_TK_NO_ERROR) status = ProCrvcollinstrAlloc(PRO_CURVCOLL_ADD_ONE_INSTR, &traj_instr);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionToReference(traj_sel, &traj_ref);
    if (status == PRO_TK_NO_ERROR) status = ProCrvcollinstrReferenceAdd(traj_instr, traj_ref);
    if (status == PRO_TK_NO_ERROR) status = ProCrvcollectionInstructionAdd(traj_collection, traj_instr);
    if (status == PRO_TK_NO_ERROR) status = ProElementCollectionSet(frame_curve_collection, traj_collection);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_traj_select, NULL, frame_curve_collection);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_FRAME_SETUP, &frame_setup);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_comp, NULL, frame_setup);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FRM_NORMAL, PRO_FRAME_NORM_ORIGIN, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_setup, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FRM_ORIENT, PRO_FRAME_MIN, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_setup, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FRM_USER_X, PRO_FRAME_DEFAULT_START_X, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_setup, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "sweep_frame_comp", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_EXT_SURF_CUT_SOLID_TYPE, 917, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_REMOVE_MATERIAL, -1, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEAT_FORM_IS_THIN, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_MATRLSIDE, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementDouble(PRO_E_THICKNESS, 0.0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SWEEP_PROF_COMP, &profile_comp);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, profile_comp);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_SWP_SEC_TYPE, PRO_SWEEP_CONST_SECTION, &profile_sec_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(profile_comp, NULL, profile_sec_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SWEEP_SECTION, &profile_section);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(profile_comp, NULL, profile_section);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_METHOD, PRO_SEC_SKETCH, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(profile_section, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SWP_ATTR, &sweep_attr);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, sweep_attr);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_END_SRF_ATTR, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_attr, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "sweep_profile_setup", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "sweep_create_incomplete", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureElemtreeExtract(&feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree);
    if (status == PRO_TK_NO_ERROR) status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR)
    {
        sketch_path_items[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        sketch_path_items[0].path_item.elem_id = PRO_E_SWEEP_PROF_COMP;
        sketch_path_items[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        sketch_path_items[1].path_item.elem_id = PRO_E_SWEEP_SECTION;
        sketch_path_items[2].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        sketch_path_items[2].path_item.elem_id = PRO_E_SKETCHER;
        status = ProElempathDataSet(sketch_path, sketch_path_items, 3);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "sweep_get_profile_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFindNamedProjectionPlaneSelection(solid, orient_plane_name, &proj_refs[0]);
    if (status == PRO_TK_NO_ERROR) status = ProSectionEntityFromProjection(section, proj_refs[0], &projected_ref_ids[0]);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendText(stage_log, sizeof(stage_log), "; sweep_profile_proj0_skip");
        status = PRO_TK_NO_ERROR;
    }
    {
        ProError secondary_status = CodexProjectSecondaryReferencePlane(
            solid,
            section,
            place_plane_name,
            orient_plane_name,
            &projected_ref_ids[1]);
        if (secondary_status != PRO_TK_NO_ERROR)
        {
            CodexAppendText(stage_log, sizeof(stage_log), "; sweep_profile_proj1_skip");
        }
    }

    for (entity_index = 0; entity_index < g_codex_helical_sweep_profile.profile_section.entity_count && status == PRO_TK_NO_ERROR; ++entity_index)
    {
        const CodexHelicalSweepEntity *entity = &g_codex_helical_sweep_profile.profile_section.entities[entity_index];
        int entity_id = -1;
        if (entity->kind == CODEX_HLSWP_ENTITY_LINE || entity->kind == CODEX_HLSWP_ENTITY_CENTERLINE)
        {
            Pro2dLinedef line;
            memset(&line, 0, sizeof(line));
            line.type = (entity->kind == CODEX_HLSWP_ENTITY_CENTERLINE) ? PRO_2D_CENTER_LINE : PRO_2D_LINE;
            line.end1[0] = entity->x1;
            line.end1[1] = entity->y1;
            line.end2[0] = entity->x2;
            line.end2[1] = entity->y2;
            status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
            if (status == PRO_TK_NO_ERROR && entity->kind == CODEX_HLSWP_ENTITY_LINE && first_line_id < 0)
            {
                first_line_id = entity_id;
                first_start_x = entity->x1;
                first_start_y = entity->y1;
                first_line_length = sqrt((entity->x2 - entity->x1) * (entity->x2 - entity->x1) +
                                         (entity->y2 - entity->y1) * (entity->y2 - entity->y1));
            }
        }
    }

    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexFinalizeHelicalProfileNativeSketchWithTrace(
            "curve_sweep_profile",
            section,
            projected_ref_ids[0],
            projected_ref_ids[1],
            first_line_id,
            first_start_x,
            first_start_y,
            first_line_length,
            stage_log,
            sizeof(stage_log));
    }
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueSet(sketch_element, (ProAppData)section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "sweep_define_profile", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
    if (status == PRO_TK_NO_ERROR) redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsRedefine(&comp_path, &feature, created_elemtree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "sweep_redefine_profile", status);
    CodexCheckpointDebug(stage_log);

cleanup:
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", stage_log[0] != '\0' ? stage_log : "; no debug generated");
    }
    if (redefine_opts != NULL) ProArrayFree((ProArray *)&redefine_opts);
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (sketch_path != NULL) ProElempathFree(&sketch_path);
    if (created_elemtree != NULL) ProFeatureElemtreeFree(&feature, created_elemtree);
    if (root != NULL) ProElementFree(&root);
    if (traj_sel != NULL) ProSelectionFree(&traj_sel);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    if (proj_refs[0] != NULL) ProSelectionFree(&proj_refs[0]);
    return status;
}
