/* Auto-extracted queue, command dispatch, and UI implementation module. */

static void CodexShowCurrentModelStatus(ProMdl model)
{
    ProError status;
    ProName model_name;
    ProMdlType model_type = PRO_MDL_UNUSED;
    wchar_t message[PRO_LINE_SIZE];

    status = ProMdlNameGet(model, model_name);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexShowMessage(L"Current model found, but name lookup failed.");
        return;
    }

    status = ProMdlTypeGet(model, &model_type);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexShowMessage(L"Current model found, but type lookup failed.");
        return;
    }

    swprintf(message, PRO_LINE_SIZE, L"Current model: %ls (%ls)", model_name, CodexModelTypeLabel(model_type));
    CodexShowMessage(message);
}

static int CodexShowModelCommand(uiCmdCmdId command, uiCmdValue *p_value, void *p_push_command_data)
{
    ProError status;
    ProMdl current_model;

    status = ProMdlCurrentGet(&current_model);
    if (status == PRO_TK_NO_ERROR)
    {
        CodexShowCurrentModelStatus(current_model);
    }
    else
    {
        CodexShowMessage(L"No active model in current Creo session.");
    }

    return 0;
}

static int CodexReadPendingJobCommand(uiCmdCmdId command, uiCmdValue *p_value, void *p_push_command_data)
{
    FILE *file = fopen(CODEX_ACTIONS_FILE, "r");
    char line[512];
    char first_action[128] = "";
    char second_action[128] = "";
    char part_name[128] = "";
    char suggested_name[128] = "";
    int action_count = 0;
    wchar_t message[PRO_LINE_SIZE];

    if (file == NULL)
    {
        file = fopen(CODEX_QUEUE_FILE, "r");
        if (file == NULL)
        {
            CodexShowMessage(L"No pending job found.");
            return 0;
        }
    }

    while (fgets(line, sizeof(line), file) != NULL)
    {
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
        {
            line[len - 1] = '\0';
            len--;
        }

        if (strncmp(line, "action=", 7) == 0)
        {
            char action_name[128] = "";
            CodexExtractActionValue(line, "action=", action_name, sizeof(action_name));
            action_count++;
            if (first_action[0] == '\0')
            {
                strncpy(first_action, action_name, sizeof(first_action) - 1);
            }
            else if (second_action[0] == '\0')
            {
                strncpy(second_action, action_name, sizeof(second_action) - 1);
            }

            if (strcmp(action_name, "create_part") == 0)
            {
                CodexExtractActionValue(line, "name=", part_name, sizeof(part_name));
            }
            else if (strcmp(action_name, "save_model") == 0 ||
                     strcmp(action_name, "save_current_model") == 0)
            {
                CodexExtractActionValue(line, "suggestedName=", suggested_name, sizeof(suggested_name));
            }
        }
        else
        {
            char *equals = strchr(line, '=');
            char *value;
            if (equals == NULL) continue;
            *equals = '\0';
            value = equals + 1;
            if (strcmp(line, "part_name") == 0)
            {
                strncpy(part_name, value, sizeof(part_name) - 1);
            }
        }
    }

    fclose(file);

    if (action_count > 0)
    {
        _snwprintf_s(
            message,
            PRO_LINE_SIZE,
            _TRUNCATE,
            L"Pending queue: %d actions, first=%hs%hs%hs",
            action_count,
            first_action[0] != '\0' ? first_action : "unknown",
            second_action[0] != '\0' ? ", next=" : "",
            second_action[0] != '\0' ? second_action : "");
        if (part_name[0] != '\0')
        {
            size_t used = wcslen(message);
            _snwprintf_s(
                message + used,
                PRO_LINE_SIZE - used,
                _TRUNCATE,
                L", part=%hs",
                part_name);
        }
        else if (suggested_name[0] != '\0')
        {
            size_t used = wcslen(message);
            _snwprintf_s(
                message + used,
                PRO_LINE_SIZE - used,
                _TRUNCATE,
                L", save=%hs",
                suggested_name);
        }
        CodexShowMessage(message);
        return 0;
    }

    if (part_name[0] == '\0')
    {
        CodexShowMessage(L"Pending job file was found, but it is incomplete.");
        return 0;
    }

    _snwprintf_s(message, PRO_LINE_SIZE, _TRUNCATE, L"Pending job: %hs", part_name);
    CodexShowMessage(message);
    return 0;
}

static int CodexLaunchPromptScriptCommand(uiCmdCmdId command, uiCmdValue *p_value, void *p_push_command_data)
{
    wchar_t *prompt = NULL;
    ProError status = CodexPromptForNaturalLanguage(&prompt);

    if (status == PRO_TK_NO_ERROR && prompt != NULL && prompt[0] != L'\0')
    {
        ProError file_status = CodexWritePromptFile(prompt);
        if (file_status == PRO_TK_NO_ERROR)
        {
            ProError launch_status = CodexLaunchHotReloadWorker();
            if (launch_status == PRO_TK_NO_ERROR)
            {
                CodexShowMessage(L"Prompt queued. Hot reload worker launched.");
            }
            else
            {
                CodexShowMessage(L"Prompt queued, but failed to launch hot reload worker.");
            }
        }
        else
        {
            CodexShowMessage(L"Prompt dialog closed, but failed to write the prompt file.");
        }
    }
    else
    {
        CodexShowMessage(L"Prompt dialog canceled.");
    }

    if (prompt != NULL)
    {
        ProWstringFree(prompt);
    }
    return 0;
}

static int CodexLaunchServerScriptCommand(uiCmdCmdId command, uiCmdValue *p_value, void *p_push_command_data)
{
    ProError status = CodexLaunchPowerShellScript(CODEX_SERVER_SCRIPT);
    if (status == PRO_TK_NO_ERROR)
    {
        CodexShowMessage(L"Copilot server launch requested.");
    }
    else
    {
        CodexShowMessage(L"Failed to launch the Copilot server script.");
    }
    return 0;
}

static int CodexExtractActionValue(const char *line, const char *key, char *buffer, size_t buffer_size)
{
    const char *found = strstr(line, key);
    const char *value_start;
    const char *value_end;
    size_t value_len;

    if (found == NULL)
    {
        return 0;
    }

    value_start = found + strlen(key);
    value_end = strchr(value_start, ';');
    if (value_end == NULL)
    {
        value_end = value_start + strlen(value_start);
    }

    value_len = (size_t)(value_end - value_start);
    if (value_len >= buffer_size)
    {
        value_len = buffer_size - 1;
    }

    strncpy(buffer, value_start, value_len);
    buffer[value_len] = '\0';
    return 1;
}

typedef struct CodexQueuedActions
{
    char part_name[128];
    char analyze_current_solid[8];
    char analyze_helical_sweep_detail[8];
    char helical_sweep_minimal[8];
    char helical_seed_sketches[8];
    char datum_plane_reference[64];
    char datum_plane_offset[64];
    char datum_plane_mode[32];
    char datum_plane_chain_reference[64];
    char datum_plane_chain_offset1[64];
    char datum_plane_chain_offset2[64];
    char sketch_profile[32];
    char sketch_reference[64];
    char sketch_offset[64];
    char sketch_orient_reference[64];
    char sketch_orient_offset[64];
    char sketch_length[64];
    char sketch_width[64];
    char extrude_profile[32];
    char extrude_reference[64];
    char extrude_offset[64];
    char extrude_orient_reference[64];
    char extrude_orient_offset[64];
    char extrude_profile_json_file[PRO_PATH_SIZE];
    char extrude_length[64];
    char extrude_width[64];
    char extrude_height[64];
    char extrude_operation[16];
    char extrude_direction[32];
    char extrude_material_side[32];
    char revolve_reference[64];
    char revolve_orient_reference[64];
    char revolve_profile_json_file[PRO_PATH_SIZE];
    char revolve_angle[64];
    char helical_sweep_json_file[PRO_PATH_SIZE];
    char helical_seed_path_json_file[PRO_PATH_SIZE];
    char helical_seed_profile_json_file[PRO_PATH_SIZE];
    char equation_curve_name[128];
    char equation_curve_csys[64];
    char equation_curve_radius[64];
    char equation_curve_length[64];
    char equation_curve_pitch[64];
    char equation_curve_param_min[64];
    char equation_curve_param_max[64];
    char equation_curve_axis[8];       /* x, y, z - 默认y */
    char equation_curve_handedness[8]; /* right, left - 默认right */
    char equation_curve_start_phase[64]; /* 起始相位角(度) - 默认0 */
    char sweep_direction_flip[8];      /* 0或1 - 默认0 */
    char eq_sweep_operation[16];       /* add|cut */
    char eq_sweep_is_protrusion[8];    /* 1=凸起, 0=切除 */
    char independent_section_json_file[PRO_PATH_SIZE];
    char independent_section_name[PRO_NAME_SIZE];
    int cut_action_count;
    char cut_profile[32];
    char cut_reference[64];
    char cut_offset[64];
    char cut_orient_reference[64];
    char cut_orient_offset[64];
    char cut_profile_json_file[PRO_PATH_SIZE];
    char cut_length[64];
    char cut_width[64];
    char cut_height[64];
    char cut_direction[32];
    char cut_material_side[32];
    struct
    {
        char profile[32];
        char reference[64];
        char offset[64];
        char orient_reference[64];
        char orient_offset[64];
        char profile_json_file[PRO_PATH_SIZE];
        char length[64];
        char width[64];
        char height[64];
        char direction[32];
        char material_side[32];
    } cut_actions[16];
    char plane_block_reference[64];
    char plane_block_offset[64];
    char plane_block_orient_reference[64];
    char plane_block_orient_offset[64];
    char plane_block_length[64];
    char plane_block_width[64];
    char plane_block_height[64];
    char test_custom_planes[8];
    char test_custom_plane_place[8];
    char test_custom_plane_orient[8];
    char test_custom_plane_aux[8];
    char bracket_length[64];
    char bracket_width[64];
    char bracket_height[64];
    char bracket_ribs[32];
    char phone_length[64];
    char phone_width[64];
    char phone_thickness[64];
    char phone_camera_length[64];
    char phone_camera_width[64];
    char phone_camera_height[64];
    char l_length[64];
    char l_width[64];
    char l_height[64];
    char hex_size[64];
    char hex_height[64];
    char block_length[64];
    char block_width[64];
    char block_height[64];
    char cylinder_diameter[64];
    char cylinder_height[64];
    char hole_diameter[64];
    char hole_count[32];
    char hole_spacing[64];
    char hole_placement[64];
    char slot_width[64];
    char slot_length[64];
    char slot2_width[64];
    char slot2_length[64];
    char slot_placement[64];
    char pattern_count[32];
    char pattern_spacing[64];
    char round_radius[64];
    char round2_radius[64];
    char round3_radius[64];
    char chamfer_size[64];
    char eq_sweep_profile_type[32];
    char eq_sweep_profile_radius[64];
    char eq_sweep_place_ref[64];
    char eq_sweep_orient_ref[64];
    char eq_sweep_pivot_ref[64];
    char eq_sweep_depth[64];
    char export_edges_sorted_by_y[8];
    char reference_strategy[64];
    char save_name[128];
} CodexQueuedActions;

typedef struct CodexCapabilitySpec
{
    const char *action_name;
    const char *family_id;
    const char *status_label;
    const char *official_basis;
} CodexCapabilitySpec;

static const CodexCapabilitySpec CODEX_CAPABILITY_SPECS[] =
{
    {"create_part", "part_bootstrap", "ready", "Core Creo TOOLKIT application flow"},
    {"analyze_current_solid", "solid_analysis", "ready", "ProSolidBodySurfaceVisit/ProSurfaceContourVisit/ProGeomitemdataGet/ProSolidOutlineGet"},
    {"analyze_helical_sweep_detail", "helical_sweep_detail_analysis", "ready", "ProFeatureNumSectionsGet/ProFeatureSectionCopy/ProFeatureElemtreeWrite specialized helical rebuild detail dump"},
    {"test_helical_sweep_minimal_json", "helical_sweep_minimal_experiment", "ready", "Official ProSweep.h minimal incomplete sweep create experiment"},
    {"create_helical_seed_sketches_json", "helical_seed_sketches", "ready", "Current-model open-path sketch feature creation using projected references + line-length dim + autodim + regenerate"},
    {"create_equation_curve", "equation_curve", "ready", "ProDtmCrv curve-from-equation feature tree using reference csys + parameter equations"},
    {"create_equation_curve_sweep", "equation_curve_sweep", "ready", "Sweep cut feature driven by equation curve trajectory using PRO_E_SWEEP_FRAME_COMP + curve collection"},
    {"create_independent_open_section_json", "independent_section_json_file", "ready", "UgSectModelCreate standalone 2D open section model (.sec) from JSON"},
    {"create_datum_plane", "datum_plane", "ready", "UgDatumCreate/TestDtmPln named planar reference offset plane"},
    {"create_origin_datum_plane", "origin_datum_plane", "ready", "TestDtmPln default csys-offset datum plane"},
    {"create_plane_offset_datum_plane", "plane_offset_datum_plane", "ready", "UgDatumCreate named plane offset datum plane"},
    {"create_two_offset_planes", "two_offset_planes", "ready", "UgDatumCreate chained plane offset datum planes"},
    {"create_plane_rectangle_sketch", "plane_rectangle_sketch", "ready", "UgDatumCreate/TestDtmPln + SketchFeatureCreate sketch-only rectangle feature"},
    {"create_rect_block", "solid_block", "ready", "UgSktFirstFeatureCreate/TestExtrude"},
    {"create_l_block", "solid_l_prism", "ready", "SketchFeatureCreate/TestExtrude + custom stable L-profile section"},
    {"create_hex_prism", "solid_hex_prism", "ready", "SketchFeatureCreate/TestExtrude + custom 2D polygon section"},
    {"create_plane_sketch_extrude", "plane_sketch_extrude", "ready", "UgDatumCreate/TestDtmPln + UgSktFirstFeatureCreate/SketchFeatureCreate external sketch protrusion"},
    {"create_plane_sketch_extrude_cut", "plane_sketch_extrude_cut", "ready", "UgDatumCreate/TestDtmPln + SketchFeatureCreate + UgSktExtrusionCut external sketch cut"},
    {"create_plane_sketch_extrude_json", "plane_sketch_extrude_json", "ready", "UgDatumCreate/TestDtmPln + SketchFeatureCreate + project profile_json brep-2d.v1 contract"},
    {"create_plane_sketch_extrude_cut_json", "plane_sketch_extrude_cut_json", "ready", "UgDatumCreate/TestDtmPln + SketchFeatureCreate + project profile_json brep-2d.v1 contract + external sketch cut"},
    {"create_revolve_cut_json", "revolve_cut_json", "ready", "UgSktRevolveThinCut + internal sketch centerline/arc section json"},
    {"create_helical_sweep_cut_json", "helical_sweep_cut_json", "in_progress", "UgCreoSweepCreate/Ug3dSweepCreate + helical sweep cut json contract"},
    {"create_block_on_new_planes", "block_on_new_planes", "ready", "plane offset datum creation + sketch-first external protrusion"},
    {"test_custom_planes", "custom_sketch_planes_preflight", "ready", "custom seed/path preflight only"},
    {"test_custom_plane_place", "custom_sketch_plane_place", "ready", "ugdatumcreate/TestDtmPln isolated place-plane validation"},
    {"test_custom_plane_orient", "custom_sketch_plane_orient", "ready", "ugdatumcreate/TestDtmPln isolated orient-plane validation"},
    {"test_custom_plane_aux", "custom_sketch_plane_aux", "ready", "ugdatumcreate/TestDtmPln isolated aux-plane validation"},
    {"create_block", "solid_block", "ready", "UgSktFirstFeatureCreate/TestExtrude"},
    {"create_circular_base", "solid_cylinder", "ready", "SketchFeatureCreate/TestExtrude"},
    {"create_cylinder", "solid_cylinder", "ready", "SketchFeatureCreate/TestExtrude"},
    {"create_u_bracket", "bracket_family", "ready", "UgSktFirstFeatureCreate/TestExtrude/SketchFeatureCreate"},
    {"create_bracket", "bracket_family", "ready", "UgSktFirstFeatureCreate/TestExtrude/SketchFeatureCreate"},
    {"create_phone_body", "phone_family", "ready", "UgSktFirstFeatureCreate/TestExtrude + staged sketch -> external sketch protrusion"},
    {"create_phone", "phone_family", "ready", "UgSktFirstFeatureCreate/TestExtrude + staged sketch -> external sketch protrusion"},
    {"create_centered_through_hole", "through_hole", "ready", "UgHoleCreate-style centered hole tree in current bridge"},
    {"create_through_hole", "through_hole", "planned", "UgHoleCreate"},
    {"create_centered_slot_cut", "slot_cut", "ready", "SketchFeatureCreate/TestExtrude + staged sketch -> external sketch cut"},
    {"cut_slot", "cut_slot", "ready", "SketchFeatureCreate/TestExtrude + staged sketch -> external sketch cut"},
    {"create_secondary_slot_cut", "slot_cut_secondary", "ready", "SketchFeatureCreate/TestExtrude + staged sketch -> external sketch cut"},
    {"pattern_hole", "pattern_hole", "planned", "Pattern samples + UgHoleCreate"},
    {"create_primary_round", "edge_round", "ready", "UgEdgeRoundCreate/UgRoundTemplate"},
    {"round_edge", "edge_round", "ready", "UgEdgeRoundCreate/UgRoundTemplate"},
    {"create_secondary_round", "edge_round_secondary", "ready", "UgEdgeRoundCreate/UgRoundTemplate"},
    {"create_tertiary_round", "edge_round_tertiary", "ready", "UgEdgeRoundCreate/UgRoundTemplate"},
    {"chamfer_edge", "edge_chamfer", "ready", "UgEdgeChamferCreate"},
    {"export_edges_sorted_by_y", "edge_export", "ready", "ProSolidBodySurfaceVisit + ProSurfaceContourVisit + ProEdgeDataGet"},
    {"save_current_model", "save_model", "ready", "Creo Toolkit save flow"},
    {"set_reference_strategy", "reference_strategy", "ready", "SKETCH_PLAYBOOK / official sketch references"}
};

static const CodexCapabilitySpec *CodexCapabilitySpecFind(const char *action_name)
{
    int i;

    if (action_name == NULL || action_name[0] == '\0')
    {
        return NULL;
    }

    for (i = 0; i < (int)(sizeof(CODEX_CAPABILITY_SPECS) / sizeof(CODEX_CAPABILITY_SPECS[0])); ++i)
    {
        if (strcmp(CODEX_CAPABILITY_SPECS[i].action_name, action_name) == 0)
        {
            return &CODEX_CAPABILITY_SPECS[i];
        }
    }

    return NULL;
}

typedef enum CodexExecutionMode
{
    CODEX_EXEC_MODE_BUILD_ONLY = 0,
    CODEX_EXEC_MODE_ANALYZE_ONLY = 1,
    CODEX_EXEC_MODE_ANALYZE_THEN_BUILD = 2
} CodexExecutionMode;

static void CodexQueuedActionsInit(CodexQueuedActions *actions)
{
    if (actions == NULL)
    {
        return;
    }

    memset(actions, 0, sizeof(*actions));
}

static void CodexQueuedActionsAppendCutAction(
    CodexQueuedActions *actions,
    const char *profile,
    const char *reference,
    const char *offset,
    const char *orient_reference,
    const char *orient_offset,
    const char *profile_json_file,
    const char *length,
    const char *width,
    const char *height,
    const char *direction,
    const char *material_side)
{
    int index;

    if (actions == NULL)
    {
        return;
    }

    if (actions->cut_action_count < 0)
    {
        actions->cut_action_count = 0;
    }

    if (actions->cut_action_count >= (int)(sizeof(actions->cut_actions) / sizeof(actions->cut_actions[0])))
    {
        return;
    }

    index = actions->cut_action_count++;
    if (profile != NULL) strncpy(actions->cut_actions[index].profile, profile, sizeof(actions->cut_actions[index].profile) - 1);
    if (reference != NULL) strncpy(actions->cut_actions[index].reference, reference, sizeof(actions->cut_actions[index].reference) - 1);
    if (offset != NULL) strncpy(actions->cut_actions[index].offset, offset, sizeof(actions->cut_actions[index].offset) - 1);
    if (orient_reference != NULL) strncpy(actions->cut_actions[index].orient_reference, orient_reference, sizeof(actions->cut_actions[index].orient_reference) - 1);
    if (orient_offset != NULL) strncpy(actions->cut_actions[index].orient_offset, orient_offset, sizeof(actions->cut_actions[index].orient_offset) - 1);
    if (profile_json_file != NULL) strncpy(actions->cut_actions[index].profile_json_file, profile_json_file, sizeof(actions->cut_actions[index].profile_json_file) - 1);
    if (length != NULL) strncpy(actions->cut_actions[index].length, length, sizeof(actions->cut_actions[index].length) - 1);
    if (width != NULL) strncpy(actions->cut_actions[index].width, width, sizeof(actions->cut_actions[index].width) - 1);
    if (height != NULL) strncpy(actions->cut_actions[index].height, height, sizeof(actions->cut_actions[index].height) - 1);
    if (direction != NULL) strncpy(actions->cut_actions[index].direction, direction, sizeof(actions->cut_actions[index].direction) - 1);
    if (material_side != NULL) strncpy(actions->cut_actions[index].material_side, material_side, sizeof(actions->cut_actions[index].material_side) - 1);
}

static void CodexResetAnalysisState(CodexSolidGeoReport *report)
{
    FILE *file = fopen(CODEX_MODEL_ANALYSIS_FILE, "w");
    if (report != NULL)
    {
        memset(report, 0, sizeof(*report));
    }
    if (file != NULL)
    {
        fputs("mode=analysis_reset\n", file);
        fclose(file);
    }
}

static CodexExecutionMode CodexDetermineExecutionMode(const CodexQueuedActions *actions)
{
    int has_build_action;

    if (actions == NULL)
    {
        return CODEX_EXEC_MODE_BUILD_ONLY;
    }

    has_build_action =
        CodexActionHasValue(actions->datum_plane_reference) ||
        CodexActionHasValue(actions->datum_plane_chain_reference) ||
        CodexActionHasValue(actions->sketch_reference) ||
        CodexActionHasValue(actions->extrude_reference) ||
        actions->cut_action_count > 0 ||
        CodexActionHasValue(actions->cut_reference) ||
        CodexActionHasValue(actions->plane_block_reference) ||
        CodexActionHasValue(actions->test_custom_planes) ||
        CodexActionHasValue(actions->test_custom_plane_place) ||
        CodexActionHasValue(actions->test_custom_plane_orient) ||
        CodexActionHasValue(actions->test_custom_plane_aux) ||
        CodexActionHasValue(actions->extrude_profile_json_file) ||
        CodexActionHasValue(actions->l_length) ||
        CodexActionHasValue(actions->hex_size) ||
        CodexActionHasValue(actions->phone_length) ||
        CodexActionHasValue(actions->bracket_length) ||
        CodexActionHasValue(actions->block_length) ||
        CodexActionHasValue(actions->cylinder_diameter) ||
        CodexActionHasValue(actions->hole_diameter) ||
        CodexActionHasValue(actions->slot_length) ||
        CodexActionHasValue(actions->pattern_count) ||
        CodexActionHasValue(actions->round_radius) ||
        CodexActionHasValue(actions->round2_radius) ||
        CodexActionHasValue(actions->round3_radius) ||
        CodexActionHasValue(actions->chamfer_size);

    if (CodexActionHasValue(actions->analyze_current_solid))
    {
        return has_build_action ? CODEX_EXEC_MODE_ANALYZE_THEN_BUILD : CODEX_EXEC_MODE_ANALYZE_ONLY;
    }

    return CODEX_EXEC_MODE_BUILD_ONLY;
}

static void CodexQueuedActionsConsumeLine(CodexQueuedActions *actions, const char *line)
{
    char action[64] = "";

    if (actions == NULL || line == NULL)
    {
        return;
    }

    if (!CodexExtractActionValue(line, "action=", action, sizeof(action)))
    {
        return;
    }

    if (strcmp(action, "create_part") == 0)
    {
        CodexExtractActionValue(line, "name=", actions->part_name, sizeof(actions->part_name));
    }
    else if (strcmp(action, "create_rect_block") == 0)
    {
        CodexExtractActionValue(line, "length=", actions->block_length, sizeof(actions->block_length));
        CodexExtractActionValue(line, "width=", actions->block_width, sizeof(actions->block_width));
        CodexExtractActionValue(line, "height=", actions->block_height, sizeof(actions->block_height));
    }
    else if (strcmp(action, "create_hex_prism") == 0)
    {
        CodexExtractActionValue(line, "size=", actions->hex_size, sizeof(actions->hex_size));
        CodexExtractActionValue(line, "height=", actions->hex_height, sizeof(actions->hex_height));
    }
    else if (strcmp(action, "create_l_block") == 0)
    {
        CodexExtractActionValue(line, "length=", actions->l_length, sizeof(actions->l_length));
        CodexExtractActionValue(line, "width=", actions->l_width, sizeof(actions->l_width));
        CodexExtractActionValue(line, "height=", actions->l_height, sizeof(actions->l_height));
    }
    else if (strcmp(action, "create_datum_plane") == 0)
    {
        strncpy(actions->datum_plane_mode, "plane", sizeof(actions->datum_plane_mode) - 1);
        CodexExtractActionValue(line, "reference=", actions->datum_plane_reference, sizeof(actions->datum_plane_reference));
        CodexExtractActionValue(line, "offset=", actions->datum_plane_offset, sizeof(actions->datum_plane_offset));
        CodexExtractActionValue(line, "mode=", actions->datum_plane_mode, sizeof(actions->datum_plane_mode));
    }
    else if (strcmp(action, "create_origin_datum_plane") == 0)
    {
        strncpy(actions->datum_plane_mode, "origin", sizeof(actions->datum_plane_mode) - 1);
        if (!CodexExtractActionValue(line, "axis=", actions->datum_plane_reference, sizeof(actions->datum_plane_reference)))
        {
            CodexExtractActionValue(line, "reference=", actions->datum_plane_reference, sizeof(actions->datum_plane_reference));
        }
        CodexExtractActionValue(line, "offset=", actions->datum_plane_offset, sizeof(actions->datum_plane_offset));
    }
    else if (strcmp(action, "create_plane_offset_datum_plane") == 0)
    {
        strncpy(actions->datum_plane_mode, "plane", sizeof(actions->datum_plane_mode) - 1);
        CodexExtractActionValue(line, "reference=", actions->datum_plane_reference, sizeof(actions->datum_plane_reference));
        CodexExtractActionValue(line, "offset=", actions->datum_plane_offset, sizeof(actions->datum_plane_offset));
    }
    else if (strcmp(action, "create_two_offset_planes") == 0)
    {
        strncpy(actions->datum_plane_mode, "plane_chain", sizeof(actions->datum_plane_mode) - 1);
        CodexExtractActionValue(line, "reference=", actions->datum_plane_chain_reference, sizeof(actions->datum_plane_chain_reference));
        CodexExtractActionValue(line, "offset1=", actions->datum_plane_chain_offset1, sizeof(actions->datum_plane_chain_offset1));
        CodexExtractActionValue(line, "offset2=", actions->datum_plane_chain_offset2, sizeof(actions->datum_plane_chain_offset2));
    }
    else if (strcmp(action, "create_plane_rectangle_sketch") == 0)
    {
        strncpy(actions->sketch_profile, "rectangle", sizeof(actions->sketch_profile) - 1);
        CodexExtractActionValue(line, "profile=", actions->sketch_profile, sizeof(actions->sketch_profile));
        CodexExtractActionValue(line, "reference=", actions->sketch_reference, sizeof(actions->sketch_reference));
        CodexExtractActionValue(line, "offset=", actions->sketch_offset, sizeof(actions->sketch_offset));
        CodexExtractActionValue(line, "orient_reference=", actions->sketch_orient_reference, sizeof(actions->sketch_orient_reference));
        CodexExtractActionValue(line, "orient_offset=", actions->sketch_orient_offset, sizeof(actions->sketch_orient_offset));
        CodexExtractActionValue(line, "length=", actions->sketch_length, sizeof(actions->sketch_length));
        CodexExtractActionValue(line, "width=", actions->sketch_width, sizeof(actions->sketch_width));
    }
    else if (strcmp(action, "create_plane_sketch_extrude") == 0)
    {
        strncpy(actions->extrude_operation, "add", sizeof(actions->extrude_operation) - 1);
        CodexExtractActionValue(line, "profile=", actions->extrude_profile, sizeof(actions->extrude_profile));
        CodexExtractActionValue(line, "reference=", actions->extrude_reference, sizeof(actions->extrude_reference));
        CodexExtractActionValue(line, "offset=", actions->extrude_offset, sizeof(actions->extrude_offset));
        CodexExtractActionValue(line, "orient_reference=", actions->extrude_orient_reference, sizeof(actions->extrude_orient_reference));
        CodexExtractActionValue(line, "orient_offset=", actions->extrude_orient_offset, sizeof(actions->extrude_orient_offset));
        CodexExtractActionValue(line, "length=", actions->extrude_length, sizeof(actions->extrude_length));
        CodexExtractActionValue(line, "width=", actions->extrude_width, sizeof(actions->extrude_width));
        CodexExtractActionValue(line, "height=", actions->extrude_height, sizeof(actions->extrude_height));
        CodexExtractActionValue(line, "direction=", actions->extrude_direction, sizeof(actions->extrude_direction));
        CodexExtractActionValue(line, "material_side=", actions->extrude_material_side, sizeof(actions->extrude_material_side));
        if (!CodexActionHasValue(actions->extrude_profile))
        {
            strncpy(actions->extrude_profile, "rectangle", sizeof(actions->extrude_profile) - 1);
        }
    }
    else if (strcmp(action, "create_plane_sketch_extrude_cut") == 0)
    {
        CodexExtractActionValue(line, "profile=", actions->cut_profile, sizeof(actions->cut_profile));
        CodexExtractActionValue(line, "reference=", actions->cut_reference, sizeof(actions->cut_reference));
        CodexExtractActionValue(line, "offset=", actions->cut_offset, sizeof(actions->cut_offset));
        CodexExtractActionValue(line, "orient_reference=", actions->cut_orient_reference, sizeof(actions->cut_orient_reference));
        CodexExtractActionValue(line, "orient_offset=", actions->cut_orient_offset, sizeof(actions->cut_orient_offset));
        CodexExtractActionValue(line, "length=", actions->cut_length, sizeof(actions->cut_length));
        CodexExtractActionValue(line, "width=", actions->cut_width, sizeof(actions->cut_width));
        CodexExtractActionValue(line, "height=", actions->cut_height, sizeof(actions->cut_height));
        CodexExtractActionValue(line, "direction=", actions->cut_direction, sizeof(actions->cut_direction));
        CodexExtractActionValue(line, "material_side=", actions->cut_material_side, sizeof(actions->cut_material_side));
        if (!CodexActionHasValue(actions->cut_profile))
        {
            strncpy(actions->cut_profile, "rectangle", sizeof(actions->cut_profile) - 1);
        }
        CodexQueuedActionsAppendCutAction(
            actions,
            CodexActionHasValue(actions->cut_profile) ? actions->cut_profile : "rectangle",
            actions->cut_reference,
            actions->cut_offset,
            actions->cut_orient_reference,
            actions->cut_orient_offset,
            "",
            actions->cut_length,
            actions->cut_width,
            actions->cut_height,
            actions->cut_direction,
            actions->cut_material_side);
    }
    else if (strcmp(action, "create_plane_sketch_extrude_cut_json") == 0)
    {
        strncpy(actions->cut_profile, "profile_json", sizeof(actions->cut_profile) - 1);
        CodexExtractActionValue(line, "reference=", actions->cut_reference, sizeof(actions->cut_reference));
        CodexExtractActionValue(line, "offset=", actions->cut_offset, sizeof(actions->cut_offset));
        CodexExtractActionValue(line, "orient_reference=", actions->cut_orient_reference, sizeof(actions->cut_orient_reference));
        CodexExtractActionValue(line, "orient_offset=", actions->cut_orient_offset, sizeof(actions->cut_orient_offset));
        CodexExtractActionValue(line, "height=", actions->cut_height, sizeof(actions->cut_height));
        CodexExtractActionValue(line, "profile_json_file=", actions->cut_profile_json_file, sizeof(actions->cut_profile_json_file));
        CodexExtractActionValue(line, "direction=", actions->cut_direction, sizeof(actions->cut_direction));
        CodexExtractActionValue(line, "material_side=", actions->cut_material_side, sizeof(actions->cut_material_side));
        CodexQueuedActionsAppendCutAction(
            actions,
            "profile_json",
            actions->cut_reference,
            actions->cut_offset,
            actions->cut_orient_reference,
            actions->cut_orient_offset,
            actions->cut_profile_json_file,
            "",
            "",
            actions->cut_height,
            actions->cut_direction,
            actions->cut_material_side);
    }
    else if (strcmp(action, "create_plane_sketch_extrude_json") == 0)
    {
        strncpy(actions->extrude_operation, "add", sizeof(actions->extrude_operation) - 1);
        strncpy(actions->extrude_profile, "profile_json", sizeof(actions->extrude_profile) - 1);
        CodexExtractActionValue(line, "reference=", actions->extrude_reference, sizeof(actions->extrude_reference));
        CodexExtractActionValue(line, "offset=", actions->extrude_offset, sizeof(actions->extrude_offset));
        CodexExtractActionValue(line, "orient_reference=", actions->extrude_orient_reference, sizeof(actions->extrude_orient_reference));
        CodexExtractActionValue(line, "orient_offset=", actions->extrude_orient_offset, sizeof(actions->extrude_orient_offset));
        CodexExtractActionValue(line, "height=", actions->extrude_height, sizeof(actions->extrude_height));
        CodexExtractActionValue(line, "profile_json_file=", actions->extrude_profile_json_file, sizeof(actions->extrude_profile_json_file));
        CodexExtractActionValue(line, "direction=", actions->extrude_direction, sizeof(actions->extrude_direction));
        CodexExtractActionValue(line, "material_side=", actions->extrude_material_side, sizeof(actions->extrude_material_side));
    }
    else if (strcmp(action, "create_revolve_cut_json") == 0)
    {
        CodexExtractActionValue(line, "reference=", actions->revolve_reference, sizeof(actions->revolve_reference));
        CodexExtractActionValue(line, "orient_reference=", actions->revolve_orient_reference, sizeof(actions->revolve_orient_reference));
        CodexExtractActionValue(line, "section_json_file=", actions->revolve_profile_json_file, sizeof(actions->revolve_profile_json_file));
        CodexExtractActionValue(line, "angle=", actions->revolve_angle, sizeof(actions->revolve_angle));
    }
    else if (strcmp(action, "create_helical_sweep_cut_json") == 0)
    {
        CodexExtractActionValue(line, "json_file=", actions->helical_sweep_json_file, sizeof(actions->helical_sweep_json_file));
    }
    else if (strcmp(action, "create_block_on_new_planes") == 0)
    {
        CodexExtractActionValue(line, "reference=", actions->plane_block_reference, sizeof(actions->plane_block_reference));
        CodexExtractActionValue(line, "offset=", actions->plane_block_offset, sizeof(actions->plane_block_offset));
        CodexExtractActionValue(line, "orient_reference=", actions->plane_block_orient_reference, sizeof(actions->plane_block_orient_reference));
        CodexExtractActionValue(line, "orient_offset=", actions->plane_block_orient_offset, sizeof(actions->plane_block_orient_offset));
        CodexExtractActionValue(line, "length=", actions->plane_block_length, sizeof(actions->plane_block_length));
        CodexExtractActionValue(line, "width=", actions->plane_block_width, sizeof(actions->plane_block_width));
        CodexExtractActionValue(line, "height=", actions->plane_block_height, sizeof(actions->plane_block_height));
        strncpy(actions->extrude_profile, "rectangle", sizeof(actions->extrude_profile) - 1);
        strncpy(actions->extrude_reference, actions->plane_block_reference, sizeof(actions->extrude_reference) - 1);
        strncpy(actions->extrude_offset, actions->plane_block_offset, sizeof(actions->extrude_offset) - 1);
        strncpy(actions->extrude_orient_reference, actions->plane_block_orient_reference, sizeof(actions->extrude_orient_reference) - 1);
        strncpy(actions->extrude_orient_offset, actions->plane_block_orient_offset, sizeof(actions->extrude_orient_offset) - 1);
        strncpy(actions->extrude_length, actions->plane_block_length, sizeof(actions->extrude_length) - 1);
        strncpy(actions->extrude_width, actions->plane_block_width, sizeof(actions->extrude_width) - 1);
        strncpy(actions->extrude_height, actions->plane_block_height, sizeof(actions->extrude_height) - 1);
    }
    else if (strcmp(action, "analyze_current_solid") == 0)
    {
        strncpy(actions->analyze_current_solid, "1", sizeof(actions->analyze_current_solid) - 1);
    }
    else if (strcmp(action, "analyze_helical_sweep_detail") == 0)
    {
        strncpy(actions->analyze_helical_sweep_detail, "1", sizeof(actions->analyze_helical_sweep_detail) - 1);
    }
    else if (strcmp(action, "test_helical_sweep_minimal_json") == 0)
    {
        strncpy(actions->helical_sweep_minimal, "1", sizeof(actions->helical_sweep_minimal) - 1);
        CodexExtractActionValue(line, "json_file=", actions->helical_sweep_json_file, sizeof(actions->helical_sweep_json_file));
    }
    else if (strcmp(action, "create_helical_seed_sketches_json") == 0)
    {
        strncpy(actions->helical_seed_sketches, "1", sizeof(actions->helical_seed_sketches) - 1);
        CodexExtractActionValue(line, "path_json_file=", actions->helical_seed_path_json_file, sizeof(actions->helical_seed_path_json_file));
        CodexExtractActionValue(line, "profile_json_file=", actions->helical_seed_profile_json_file, sizeof(actions->helical_seed_profile_json_file));
    }
    else if (strcmp(action, "create_equation_curve") == 0)
    {
        CodexExtractActionValue(line, "name=", actions->equation_curve_name, sizeof(actions->equation_curve_name));
        CodexExtractActionValue(line, "csys=", actions->equation_curve_csys, sizeof(actions->equation_curve_csys));
        CodexExtractActionValue(line, "radius=", actions->equation_curve_radius, sizeof(actions->equation_curve_radius));
        CodexExtractActionValue(line, "length=", actions->equation_curve_length, sizeof(actions->equation_curve_length));
        CodexExtractActionValue(line, "pitch=", actions->equation_curve_pitch, sizeof(actions->equation_curve_pitch));
        CodexExtractActionValue(line, "param_min=", actions->equation_curve_param_min, sizeof(actions->equation_curve_param_min));
        CodexExtractActionValue(line, "param_max=", actions->equation_curve_param_max, sizeof(actions->equation_curve_param_max));
        CodexExtractActionValue(line, "axis=", actions->equation_curve_axis, sizeof(actions->equation_curve_axis));
        CodexExtractActionValue(line, "handedness=", actions->equation_curve_handedness, sizeof(actions->equation_curve_handedness));
        CodexExtractActionValue(line, "start_phase_deg=", actions->equation_curve_start_phase, sizeof(actions->equation_curve_start_phase));
    }
    else if (strcmp(action, "create_independent_open_section_json") == 0)
    {
        CodexExtractActionValue(line, "json_file=", actions->independent_section_json_file, sizeof(actions->independent_section_json_file));
        CodexExtractActionValue(line, "name=", actions->independent_section_name, sizeof(actions->independent_section_name));
    }
    else if (strcmp(action, "test_custom_planes") == 0)
    {
        strncpy(actions->test_custom_planes, "1", sizeof(actions->test_custom_planes) - 1);
    }
    else if (strcmp(action, "test_custom_plane_place") == 0)
    {
        strncpy(actions->test_custom_plane_place, "1", sizeof(actions->test_custom_plane_place) - 1);
    }
    else if (strcmp(action, "test_custom_plane_orient") == 0)
    {
        strncpy(actions->test_custom_plane_orient, "1", sizeof(actions->test_custom_plane_orient) - 1);
    }
    else if (strcmp(action, "test_custom_plane_aux") == 0)
    {
        strncpy(actions->test_custom_plane_aux, "1", sizeof(actions->test_custom_plane_aux) - 1);
    }
    else if (strcmp(action, "create_block") == 0)
    {
        CodexExtractActionValue(line, "length=", actions->block_length, sizeof(actions->block_length));
        CodexExtractActionValue(line, "width=", actions->block_width, sizeof(actions->block_width));
        CodexExtractActionValue(line, "height=", actions->block_height, sizeof(actions->block_height));
    }
    else if (strcmp(action, "create_circular_base") == 0)
    {
        CodexExtractActionValue(line, "diameter=", actions->cylinder_diameter, sizeof(actions->cylinder_diameter));
        CodexExtractActionValue(line, "height=", actions->cylinder_height, sizeof(actions->cylinder_height));
    }
    else if (strcmp(action, "create_u_bracket") == 0)
    {
        CodexExtractActionValue(line, "length=", actions->bracket_length, sizeof(actions->bracket_length));
        CodexExtractActionValue(line, "width=", actions->bracket_width, sizeof(actions->bracket_width));
        CodexExtractActionValue(line, "height=", actions->bracket_height, sizeof(actions->bracket_height));
        CodexExtractActionValue(line, "ribs=", actions->bracket_ribs, sizeof(actions->bracket_ribs));
    }
    else if (strcmp(action, "create_bracket") == 0)
    {
        CodexExtractActionValue(line, "length=", actions->bracket_length, sizeof(actions->bracket_length));
        CodexExtractActionValue(line, "width=", actions->bracket_width, sizeof(actions->bracket_width));
        CodexExtractActionValue(line, "height=", actions->bracket_height, sizeof(actions->bracket_height));
        CodexExtractActionValue(line, "ribs=", actions->bracket_ribs, sizeof(actions->bracket_ribs));
    }
    else if (strcmp(action, "create_phone_body") == 0)
    {
        CodexExtractActionValue(line, "length=", actions->phone_length, sizeof(actions->phone_length));
        CodexExtractActionValue(line, "width=", actions->phone_width, sizeof(actions->phone_width));
        CodexExtractActionValue(line, "thickness=", actions->phone_thickness, sizeof(actions->phone_thickness));
        CodexExtractActionValue(line, "camera_length=", actions->phone_camera_length, sizeof(actions->phone_camera_length));
        CodexExtractActionValue(line, "camera_width=", actions->phone_camera_width, sizeof(actions->phone_camera_width));
        CodexExtractActionValue(line, "camera_height=", actions->phone_camera_height, sizeof(actions->phone_camera_height));
    }
    else if (strcmp(action, "create_phone") == 0)
    {
        CodexExtractActionValue(line, "length=", actions->phone_length, sizeof(actions->phone_length));
        CodexExtractActionValue(line, "width=", actions->phone_width, sizeof(actions->phone_width));
        CodexExtractActionValue(line, "thickness=", actions->phone_thickness, sizeof(actions->phone_thickness));
        CodexExtractActionValue(line, "camera_length=", actions->phone_camera_length, sizeof(actions->phone_camera_length));
        CodexExtractActionValue(line, "camera_width=", actions->phone_camera_width, sizeof(actions->phone_camera_width));
        CodexExtractActionValue(line, "camera_height=", actions->phone_camera_height, sizeof(actions->phone_camera_height));
    }
    else if (strcmp(action, "create_cylinder") == 0)
    {
        CodexExtractActionValue(line, "diameter=", actions->cylinder_diameter, sizeof(actions->cylinder_diameter));
        CodexExtractActionValue(line, "height=", actions->cylinder_height, sizeof(actions->cylinder_height));
    }
    else if (strcmp(action, "create_through_hole") == 0)
    {
        CodexExtractActionValue(line, "diameter=", actions->hole_diameter, sizeof(actions->hole_diameter));
        CodexExtractActionValue(line, "count=", actions->hole_count, sizeof(actions->hole_count));
        CodexExtractActionValue(line, "spacing=", actions->hole_spacing, sizeof(actions->hole_spacing));
        CodexExtractActionValue(line, "placement=", actions->hole_placement, sizeof(actions->hole_placement));
    }
    else if (strcmp(action, "create_centered_through_hole") == 0)
    {
        CodexExtractActionValue(line, "diameter=", actions->hole_diameter, sizeof(actions->hole_diameter));
        CodexExtractActionValue(line, "count=", actions->hole_count, sizeof(actions->hole_count));
        CodexExtractActionValue(line, "spacing=", actions->hole_spacing, sizeof(actions->hole_spacing));
        CodexExtractActionValue(line, "placement=", actions->hole_placement, sizeof(actions->hole_placement));
    }
    else if (strcmp(action, "create_centered_slot_cut") == 0)
    {
        CodexExtractActionValue(line, "slot_width=", actions->slot_width, sizeof(actions->slot_width));
        CodexExtractActionValue(line, "slot_length=", actions->slot_length, sizeof(actions->slot_length));
        CodexExtractActionValue(line, "placement=", actions->slot_placement, sizeof(actions->slot_placement));
    }
    else if (strcmp(action, "cut_slot") == 0)
    {
        CodexExtractActionValue(line, "slot_width=", actions->slot_width, sizeof(actions->slot_width));
        CodexExtractActionValue(line, "slot_length=", actions->slot_length, sizeof(actions->slot_length));
        CodexExtractActionValue(line, "placement=", actions->slot_placement, sizeof(actions->slot_placement));
    }
    else if (strcmp(action, "create_secondary_slot_cut") == 0)
    {
        CodexExtractActionValue(line, "slot_width=", actions->slot2_width, sizeof(actions->slot2_width));
        CodexExtractActionValue(line, "slot_length=", actions->slot2_length, sizeof(actions->slot2_length));
    }
    else if (strcmp(action, "cut_slot_secondary") == 0)
    {
        CodexExtractActionValue(line, "slot_width=", actions->slot2_width, sizeof(actions->slot2_width));
        CodexExtractActionValue(line, "slot_length=", actions->slot2_length, sizeof(actions->slot2_length));
    }
    else if (strcmp(action, "pattern_hole") == 0)
    {
        CodexExtractActionValue(line, "count=", actions->pattern_count, sizeof(actions->pattern_count));
        CodexExtractActionValue(line, "spacing=", actions->pattern_spacing, sizeof(actions->pattern_spacing));
        CodexExtractActionValue(line, "diameter=", actions->hole_diameter, sizeof(actions->hole_diameter));
    }
    else if (strcmp(action, "round_edge") == 0)
    {
        CodexExtractActionValue(line, "radius=", actions->round_radius, sizeof(actions->round_radius));
    }
    else if (strcmp(action, "create_primary_round") == 0)
    {
        CodexExtractActionValue(line, "radius=", actions->round_radius, sizeof(actions->round_radius));
    }
    else if (strcmp(action, "create_secondary_round") == 0)
    {
        CodexExtractActionValue(line, "radius=", actions->round2_radius, sizeof(actions->round2_radius));
    }
    else if (strcmp(action, "create_tertiary_round") == 0)
    {
        CodexExtractActionValue(line, "radius=", actions->round3_radius, sizeof(actions->round3_radius));
    }
    else if (strcmp(action, "round_edge_secondary") == 0)
    {
        CodexExtractActionValue(line, "radius=", actions->round2_radius, sizeof(actions->round2_radius));
    }
    else if (strcmp(action, "chamfer_edge") == 0)
    {
        CodexExtractActionValue(line, "size=", actions->chamfer_size, sizeof(actions->chamfer_size));
    }
    else if (strcmp(action, "create_equation_curve_sweep") == 0)
    {
        CodexExtractActionValue(line, "operation=", actions->eq_sweep_operation, sizeof(actions->eq_sweep_operation));
        CodexExtractActionValue(line, "profile=", actions->eq_sweep_profile_type, sizeof(actions->eq_sweep_profile_type));
        CodexExtractActionValue(line, "radius=", actions->eq_sweep_profile_radius, sizeof(actions->eq_sweep_profile_radius));
        CodexExtractActionValue(line, "place_ref=", actions->eq_sweep_place_ref, sizeof(actions->eq_sweep_place_ref));
        CodexExtractActionValue(line, "orient_ref=", actions->eq_sweep_orient_ref, sizeof(actions->eq_sweep_orient_ref));
        CodexExtractActionValue(line, "pivot_ref=", actions->eq_sweep_pivot_ref, sizeof(actions->eq_sweep_pivot_ref));
        CodexExtractActionValue(line, "depth=", actions->eq_sweep_depth, sizeof(actions->eq_sweep_depth));
        CodexExtractActionValue(line, "flip=", actions->sweep_direction_flip, sizeof(actions->sweep_direction_flip));
        CodexExtractActionValue(line, "is_protrusion=", actions->eq_sweep_is_protrusion, sizeof(actions->eq_sweep_is_protrusion));
    }
    else if (strcmp(action, "export_edges_sorted_by_y") == 0)
    {
        strncpy(actions->export_edges_sorted_by_y, "1", sizeof(actions->export_edges_sorted_by_y) - 1);
    }
    else if (strcmp(action, "set_reference_strategy") == 0)
    {
        CodexExtractActionValue(line, "mode=", actions->reference_strategy, sizeof(actions->reference_strategy));
    }
    else if (strcmp(action, "save_model") == 0)
    {
        CodexExtractActionValue(line, "suggestedName=", actions->save_name, sizeof(actions->save_name));
    }
    else if (strcmp(action, "save_current_model") == 0)
    {
        CodexExtractActionValue(line, "suggestedName=", actions->save_name, sizeof(actions->save_name));
    }
}

static int CodexLoadQueuedActions(FILE *file, CodexQueuedActions *actions)
{
    char line[512];

    if (file == NULL || actions == NULL)
    {
        return 0;
    }

    CodexQueuedActionsInit(actions);
    while (fgets(line, sizeof(line), file) != NULL)
    {
        CodexQueuedActionsConsumeLine(actions, line);
    }

    return 1;
}

static int CodexExtractActionNameFromLine(const char *line, char *action, size_t action_size)
{
    if (action == NULL || action_size == 0)
    {
        return 0;
    }

    action[0] = '\0';
    if (line == NULL)
    {
        return 0;
    }

    return CodexExtractActionValue(line, "action=", action, action_size);
}

static int CodexIsSequentialPackagedAction(const char *action)
{
    if (action == NULL || action[0] == '\0')
    {
        return 0;
    }

    return
        strcmp(action, "create_part") == 0 ||
        strcmp(action, "create_cylinder") == 0 ||
        strcmp(action, "create_plane_sketch_extrude") == 0 ||
        strcmp(action, "create_plane_sketch_extrude_json") == 0 ||
        strcmp(action, "create_plane_sketch_extrude_cut") == 0 ||
        strcmp(action, "create_plane_sketch_extrude_cut_json") == 0 ||
        strcmp(action, "create_helical_sweep_cut_json") == 0 ||
        strcmp(action, "create_revolve_cut_json") == 0 ||
        strcmp(action, "create_primary_round") == 0 ||
        strcmp(action, "create_secondary_round") == 0 ||
        strcmp(action, "create_tertiary_round") == 0 ||
        strcmp(action, "chamfer_edge") == 0 ||
        strcmp(action, "export_edges_sorted_by_y") == 0 ||
        strcmp(action, "create_datum_plane") == 0 ||
        strcmp(action, "create_origin_datum_plane") == 0 ||
        strcmp(action, "create_plane_offset_datum_plane") == 0 ||
        strcmp(action, "create_two_offset_planes") == 0 ||
        strcmp(action, "save_current_model") == 0 ||
        strcmp(action, "save_model") == 0 ||
        strcmp(action, "analyze_current_solid") == 0 ||
        strcmp(action, "analyze_helical_sweep_detail") == 0 ||
        strcmp(action, "test_helical_sweep_minimal_json") == 0 ||
        strcmp(action, "create_helical_seed_sketches_json") == 0 ||
        strcmp(action, "create_equation_curve") == 0 ||
        strcmp(action, "create_equation_curve_sweep") == 0 ||
        strcmp(action, "create_independent_open_section_json") == 0;
}

static int CodexQueuedLinesAreSequentialCompatible(char lines[][512], int line_count)
{
    int i;

    if (lines == NULL || line_count <= 0)
    {
        return 0;
    }

    for (i = 0; i < line_count; ++i)
    {
        char action[64];
        if (!CodexExtractActionNameFromLine(lines[i], action, sizeof(action)))
        {
            continue;
        }
        if (!CodexIsSequentialPackagedAction(action))
        {
            return 0;
        }
    }

    return 1;
}

static ProError CodexExecuteSequentialPackagedAction(
    ProMdl current_model,
    ProSolid solid,
    const CodexQueuedActions *actions,
    int action_instance_id,
    char *summary,
    size_t summary_size)
{
    ProError custom_plane_status = PRO_TK_E_NOT_FOUND;

    if (CodexActionHasValue(actions->part_name))
    {
        char fragment[192];
        snprintf(
            fragment,
            sizeof(fragment),
            "; create_part acknowledged using active part%s%s",
            actions->part_name[0] != '\0' ? " requested=" : "",
            actions->part_name[0] != '\0' ? actions->part_name : "");
        CodexAppendText(summary, summary_size, fragment);
        return PRO_TK_NO_ERROR;
    }

    if (CodexActionHasValue(actions->analyze_current_solid))
    {
        CodexSolidGeoReport geo_report;
        ProError analysis_status;

        CodexResetAnalysisState(&geo_report);
        CodexAppendDebugFile("stage=before_solid_analysis");
        analysis_status = CodexAnalyzeCurrentSolid(solid, "", &geo_report);
        CodexAppendDebugFile("stage=after_solid_analysis");
        if (analysis_status == PRO_TK_NO_ERROR)
        {
            char fragment[192];
            snprintf(
                fragment,
                sizeof(fragment),
                "; solid analyzed (planes=%d, largest_plane=%d, global_edges=%d)",
                geo_report.planar_surface_count,
                geo_report.largest_plane_found,
                geo_report.projection_global_edge_pool_count);
            CodexAppendText(summary, summary_size, fragment);
            return PRO_TK_NO_ERROR;
        }
        CodexAppendText(summary, summary_size, "; solid analysis failed");
        return analysis_status;
    }

    if (CodexActionHasValue(actions->analyze_helical_sweep_detail))
    {
        ProError detail_status;

        CodexAppendDebugFile("stage=before_helical_sweep_detail_analysis");
        detail_status = CodexWriteHelicalSweepDetailReport(
            solid,
            CodexActionHasValue(actions->part_name) ? actions->part_name : "");
        CodexAppendDebugFile("stage=after_helical_sweep_detail_analysis");
        if (detail_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, summary_size, "; helical sweep detail analyzed");
            return PRO_TK_NO_ERROR;
        }
        CodexAppendText(summary, summary_size, "; helical sweep detail analysis failed");
        return detail_status;
    }

    if (CodexActionHasValue(actions->cylinder_diameter))
    {
        ProError cylinder_status = PRO_TK_NO_ERROR;
        ProErrorlist cylinder_errors;
        char cylinder_debug[768] = "";
        double diameter_value = CodexActionToDouble(actions->cylinder_diameter);
        double height_value = CodexActionHasValue(actions->cylinder_height)
            ? CodexActionToDouble(actions->cylinder_height)
            : 20.0;

        memset(&cylinder_errors, 0, sizeof(cylinder_errors));
        CodexAppendDebugFile("stage=before_cylinder_creation");
        cylinder_status = CodexCreateCylinderFeature(
            solid,
            diameter_value,
            height_value,
            &cylinder_errors,
            cylinder_debug,
            sizeof(cylinder_debug));
        CodexAppendDebugFile("stage=after_cylinder_creation");
        if (cylinder_status == PRO_TK_NO_ERROR)
        {
            char fragment[192];
            snprintf(
                fragment,
                sizeof(fragment),
                "; cylinder succeeded diameter=%.3f height=%.3f",
                diameter_value,
                height_value);
            CodexAppendText(summary, summary_size, fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, summary_size, "cylinder", cylinder_status, &cylinder_errors, cylinder_debug);
        }
        return cylinder_status;
    }

    if (CodexActionHasValue(actions->extrude_profile_json_file))
    {
        const char *place_ref_src = CodexActionHasValue(actions->extrude_reference) ? actions->extrude_reference : "FRONT";
        const char *orient_ref_src = CodexActionHasValue(actions->extrude_orient_reference) ? actions->extrude_orient_reference : "TOP";
        double place_offset = CodexActionHasValue(actions->extrude_offset) ? CodexActionToDouble(actions->extrude_offset) : 6.0;
        double orient_offset = CodexActionHasValue(actions->extrude_orient_offset) ? CodexActionToDouble(actions->extrude_orient_offset) : 10.0;
        double height = CodexActionHasValue(actions->extrude_height) ? CodexActionToDouble(actions->extrude_height) : 20.0;
        wchar_t unique_place_plane_name[64];
        wchar_t place_ref_w[64];
        wchar_t orient_ref_w[64];
        char create_place_log[512] = "";
        char extrude_log[768] = "";
        ProErrorlist local_errors;

        memset(place_ref_w, 0, sizeof(place_ref_w));
        memset(orient_ref_w, 0, sizeof(orient_ref_w));
        CodexFormatUniqueFeatureName(L"CDEX_EXTRUDE_PLACE", action_instance_id, unique_place_plane_name, sizeof(unique_place_plane_name) / sizeof(unique_place_plane_name[0]));
        memset(&local_errors, 0, sizeof(local_errors));
        CodexClearLoadedProfileJson();

        CodexAppendDebugFile("stage=before_plane_plus_profile_json_extrude_create");
        custom_plane_status = CodexLoadProfileJsonFromFile(
            actions->extrude_profile_json_file,
            extrude_log,
            sizeof(extrude_log));
        if (custom_plane_status == PRO_TK_NO_ERROR &&
            MultiByteToWideChar(CP_UTF8, 0, place_ref_src, -1, place_ref_w, (int)(sizeof(place_ref_w) / sizeof(place_ref_w[0]))) <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
        }
        else if (custom_plane_status == PRO_TK_NO_ERROR &&
            MultiByteToWideChar(CP_UTF8, 0, orient_ref_src, -1, orient_ref_w, (int)(sizeof(orient_ref_w) / sizeof(orient_ref_w[0]))) <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
        }
        else if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            custom_plane_status = CodexCreateDatumPlaneFromNamedReference(
                solid,
                place_ref_w,
                place_offset,
                unique_place_plane_name,
                create_place_log,
                sizeof(create_place_log));
            if (custom_plane_status == PRO_TK_NO_ERROR)
            {
                custom_plane_status = CodexCreateProfileJsonSketchCurveOnNamedPlanes(
                    solid,
                    height,
                    unique_place_plane_name,
                    orient_ref_w,
                    &local_errors,
                    extrude_log,
                    sizeof(extrude_log));
            }
        }
        CodexAppendDebugFile("stage=after_plane_plus_profile_json_extrude_create");
        if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            char fragment[320];
            snprintf(
                fragment,
                sizeof(fragment),
                "; plane+profile_json extrude succeeded file=%s ref=%s place=%.3f orient_ref=%s orient_offset=%.3f height=%.3f",
                actions->extrude_profile_json_file,
                place_ref_src,
                place_offset,
                orient_ref_src,
                orient_offset,
                height);
            CodexAppendText(summary, summary_size, fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, summary_size, "plane plus profile_json extrude", custom_plane_status, &local_errors, extrude_log[0] != '\0' ? extrude_log : create_place_log);
        }
        CodexClearLoadedProfileJson();
        return custom_plane_status;
    }

    if (CodexActionHasValue(actions->extrude_reference) || CodexActionHasValue(actions->plane_block_reference))
    {
        const char *extrude_profile = CodexActionHasValue(actions->extrude_profile) ? actions->extrude_profile : "rectangle";
        const char *place_ref_src = CodexActionHasValue(actions->extrude_reference) ? actions->extrude_reference : actions->plane_block_reference;
        const char *orient_ref_src = CodexActionHasValue(actions->extrude_orient_reference) ? actions->extrude_orient_reference : (CodexActionHasValue(actions->plane_block_orient_reference) ? actions->plane_block_orient_reference : "TOP");
        double place_offset = CodexActionHasValue(actions->extrude_offset) ? CodexActionToDouble(actions->extrude_offset) : (CodexActionHasValue(actions->plane_block_offset) ? CodexActionToDouble(actions->plane_block_offset) : 6.0);
        double orient_offset = CodexActionHasValue(actions->extrude_orient_offset) ? CodexActionToDouble(actions->extrude_orient_offset) : (CodexActionHasValue(actions->plane_block_orient_offset) ? CodexActionToDouble(actions->plane_block_orient_offset) : 10.0);
        double length = CodexActionHasValue(actions->extrude_length) ? CodexActionToDouble(actions->extrude_length) : (CodexActionHasValue(actions->plane_block_length) ? CodexActionToDouble(actions->plane_block_length) : 80.0);
        double width = CodexActionHasValue(actions->extrude_width) ? CodexActionToDouble(actions->extrude_width) : (CodexActionHasValue(actions->plane_block_width) ? CodexActionToDouble(actions->plane_block_width) : 50.0);
        double height = CodexActionHasValue(actions->extrude_height) ? CodexActionToDouble(actions->extrude_height) : (CodexActionHasValue(actions->plane_block_height) ? CodexActionToDouble(actions->plane_block_height) : 20.0);
        int extrude_std_direction = 1;
        int extrude_material_side = 0;
        wchar_t unique_place_plane_name[64];
        wchar_t place_ref_w[64];
        wchar_t orient_ref_w[64];
        char create_place_log[512] = "";
        char extrude_log[768] = "";
        ProErrorlist local_errors;

        memset(place_ref_w, 0, sizeof(place_ref_w));
        memset(orient_ref_w, 0, sizeof(orient_ref_w));
        if (CodexActionHasValue(actions->extrude_direction))
        {
            if (strcmp(actions->extrude_direction, "-1") == 0 || _stricmp(actions->extrude_direction, "negative") == 0 || _stricmp(actions->extrude_direction, "reverse") == 0)
            {
                extrude_std_direction = -1;
            }
            else if (strcmp(actions->extrude_direction, "1") == 0 || _stricmp(actions->extrude_direction, "positive") == 0 || _stricmp(actions->extrude_direction, "forward") == 0)
            {
                extrude_std_direction = 1;
            }
        }
        if (CodexActionHasValue(actions->extrude_material_side))
        {
            extrude_material_side = atoi(actions->extrude_material_side);
        }
        CodexFormatUniqueFeatureName(L"CDEX_EXTRUDE_PLACE", action_instance_id, unique_place_plane_name, sizeof(unique_place_plane_name) / sizeof(unique_place_plane_name[0]));
        memset(&local_errors, 0, sizeof(local_errors));

        CodexAppendDebugFile("stage=before_plane_plus_extrude_create");
        if (_stricmp(extrude_profile, "rectangle") != 0 && _stricmp(extrude_profile, "circle") != 0)
        {
            custom_plane_status = PRO_TK_UNSUPPORTED;
            snprintf(extrude_log, sizeof(extrude_log), "; unsupported extrude profile=%s; current packaged interface supports rectangle/circle only", extrude_profile);
        }
        else if (MultiByteToWideChar(CP_UTF8, 0, place_ref_src, -1, place_ref_w, (int)(sizeof(place_ref_w) / sizeof(place_ref_w[0]))) <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
        }
        else if (MultiByteToWideChar(CP_UTF8, 0, orient_ref_src, -1, orient_ref_w, (int)(sizeof(orient_ref_w) / sizeof(orient_ref_w[0]))) <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
        }
        else
        {
            custom_plane_status = CodexCreateDatumPlaneFromNamedReference(
                solid,
                place_ref_w,
                place_offset,
                unique_place_plane_name,
                create_place_log,
                sizeof(create_place_log));
            if (custom_plane_status == PRO_TK_NO_ERROR)
            {
                if (_stricmp(extrude_profile, "circle") == 0)
                {
                    custom_plane_status = CodexCreateCircleSketchProtrusionOnNamedPlanes(
                        solid,
                        length,
                        height,
                        unique_place_plane_name,
                        orient_ref_w,
                        extrude_std_direction,
                        extrude_material_side,
                        &local_errors,
                        extrude_log,
                        sizeof(extrude_log));
                }
                else
                {
                    custom_plane_status = CodexCreateRectangleSketchProtrusionOnNamedPlanes(
                        solid,
                        length,
                        width,
                        height,
                        unique_place_plane_name,
                        place_ref_w,
                        orient_ref_w,
                        &local_errors,
                        extrude_log,
                        sizeof(extrude_log));
                }
            }
        }
        CodexAppendDebugFile("stage=after_plane_plus_extrude_create");
        if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            char fragment[256];
            snprintf(
                fragment,
                sizeof(fragment),
                "; plane+extrude succeeded profile=%s ref=%s place=%.3f orient_ref=%s orient_offset=%.3f size=%.3fx%.3fx%.3f",
                extrude_profile,
                place_ref_src,
                place_offset,
                orient_ref_src,
                orient_offset,
                length,
                width,
                height);
            CodexAppendText(summary, summary_size, fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, summary_size, "plane plus extrude", custom_plane_status, &local_errors, extrude_log[0] != '\0' ? extrude_log : create_place_log);
        }
        return custom_plane_status;
    }

    if (actions->cut_action_count > 0)
    {
        int i;
        ProError overall_status = PRO_TK_NO_ERROR;
        for (i = 0; i < actions->cut_action_count; ++i)
        {
            const char *cut_profile = CodexActionHasValue(actions->cut_actions[i].profile) ? actions->cut_actions[i].profile : "rectangle";
            const char *place_ref_src = actions->cut_actions[i].reference;
            const char *orient_ref_src = CodexActionHasValue(actions->cut_actions[i].orient_reference) ? actions->cut_actions[i].orient_reference : "TOP";
            double place_offset = CodexActionHasValue(actions->cut_actions[i].offset) ? CodexActionToDouble(actions->cut_actions[i].offset) : 6.0;
            double orient_offset = CodexActionHasValue(actions->cut_actions[i].orient_offset) ? CodexActionToDouble(actions->cut_actions[i].orient_offset) : 10.0;
            double length = CodexActionHasValue(actions->cut_actions[i].length) ? CodexActionToDouble(actions->cut_actions[i].length) : 40.0;
            double width = CodexActionHasValue(actions->cut_actions[i].width) ? CodexActionToDouble(actions->cut_actions[i].width) : 20.0;
            double height = CodexActionHasValue(actions->cut_actions[i].height) ? CodexActionToDouble(actions->cut_actions[i].height) : 10.0;
            int cut_std_direction;
            int cut_material_side;
            wchar_t unique_cut_plane_name[64];
            wchar_t place_ref_w[64];
            wchar_t orient_ref_w[64];
            char cut_place_log[512] = "";
            char cut_log[768] = "";
            ProErrorlist cut_errors;
            ProError line_status;
            char stage_line[96];

            memset(place_ref_w, 0, sizeof(place_ref_w));
            memset(orient_ref_w, 0, sizeof(orient_ref_w));
            CodexChooseDefaultCutSide(place_ref_src, place_offset, &cut_std_direction, &cut_material_side);
            cut_std_direction = CodexParseCutDirectionValue(actions->cut_actions[i].direction, cut_std_direction);
            cut_material_side = CodexParseCutMaterialSideValue(actions->cut_actions[i].material_side, cut_material_side);
            CodexFormatUniqueFeatureName(L"CDEX_CUT_PLACE", action_instance_id * 100 + (i + 1), unique_cut_plane_name, sizeof(unique_cut_plane_name) / sizeof(unique_cut_plane_name[0]));
            memset(&cut_errors, 0, sizeof(cut_errors));

            snprintf(stage_line, sizeof(stage_line), "stage=before_plane_plus_extrude_cut_create_%d", i + 1);
            CodexAppendDebugFile(stage_line);
            if (_stricmp(cut_profile, "rectangle") != 0 && _stricmp(cut_profile, "profile_json") != 0)
            {
                line_status = PRO_TK_UNSUPPORTED;
                snprintf(cut_log, sizeof(cut_log), "; unsupported cut profile=%s; current packaged interface supports rectangle/profile_json only", cut_profile);
            }
            else if (MultiByteToWideChar(CP_UTF8, 0, place_ref_src, -1, place_ref_w, (int)(sizeof(place_ref_w) / sizeof(place_ref_w[0]))) <= 0)
            {
                line_status = PRO_TK_BAD_INPUTS;
            }
            else if (MultiByteToWideChar(CP_UTF8, 0, orient_ref_src, -1, orient_ref_w, (int)(sizeof(orient_ref_w) / sizeof(orient_ref_w[0]))) <= 0)
            {
                line_status = PRO_TK_BAD_INPUTS;
            }
            else
            {
                line_status = CodexCreateDatumPlaneFromNamedReference(
                    solid,
                    place_ref_w,
                    place_offset,
                    unique_cut_plane_name,
                    cut_place_log,
                    sizeof(cut_place_log));
                if (line_status == PRO_TK_NO_ERROR)
                {
                    if (_stricmp(cut_profile, "profile_json") == 0)
                    {
                        line_status = CodexLoadProfileJsonFromFile(
                            actions->cut_actions[i].profile_json_file,
                            cut_log,
                            sizeof(cut_log));
                        if (line_status == PRO_TK_NO_ERROR)
                        {
                            line_status = CodexCreateProfileJsonSketchCutOnNamedPlanes(
                                solid,
                                height,
                                unique_cut_plane_name,
                                place_ref_w,
                                orient_ref_w,
                                cut_std_direction,
                                cut_material_side,
                                &cut_errors,
                                cut_log,
                                sizeof(cut_log));
                        }
                        CodexClearLoadedProfileJson();
                    }
                    else
                    {
                        line_status = CodexCreateRectangleSketchCutOnNamedPlanes(
                            solid,
                            length,
                            width,
                            height,
                            unique_cut_plane_name,
                            place_ref_w,
                            orient_ref_w,
                            cut_std_direction,
                            cut_material_side,
                            &cut_errors,
                            cut_log,
                            sizeof(cut_log));
                    }
                }
            }
            snprintf(stage_line, sizeof(stage_line), "stage=after_plane_plus_extrude_cut_create_%d", i + 1);
            CodexAppendDebugFile(stage_line);

            if (line_status == PRO_TK_NO_ERROR)
            {
                char fragment[320];
                snprintf(
                    fragment,
                    sizeof(fragment),
                    "; cut[%d] succeeded profile=%s ref=%s place=%.3f orient_ref=%s orient_offset=%.3f size=%.3fx%.3fx%.3f",
                    i + 1,
                    cut_profile,
                    place_ref_src,
                    place_offset,
                    orient_ref_src,
                    orient_offset,
                    length,
                    width,
                    height);
                CodexAppendText(summary, summary_size, fragment);
            }
            else
            {
                CodexAppendFeatureFailureSummary(summary, summary_size, "plane plus extrude cut", line_status, &cut_errors, cut_log[0] != '\0' ? cut_log : cut_place_log);
                overall_status = line_status;
            }
        }
        return overall_status;
    }

    if (CodexActionHasValue(actions->revolve_profile_json_file))
    {
        ProError revolve_status = PRO_TK_NO_ERROR;
        ProErrorlist revolve_errors;
        char revolve_debug[768] = "";
        wchar_t place_ref_w[64];
        wchar_t orient_ref_w[64];
        int place_len = 0;
        int orient_len = 0;
        double angle_value = CodexActionHasValue(actions->revolve_angle) ? CodexActionToDouble(actions->revolve_angle) : 360.0;

        memset(&revolve_errors, 0, sizeof(revolve_errors));
        memset(place_ref_w, 0, sizeof(place_ref_w));
        memset(orient_ref_w, 0, sizeof(orient_ref_w));

        if (!CodexActionHasValue(actions->revolve_reference) || !CodexActionHasValue(actions->revolve_orient_reference))
        {
            return PRO_TK_BAD_INPUTS;
        }

        place_len = MultiByteToWideChar(CP_UTF8, 0, actions->revolve_reference, -1, place_ref_w, (int)(sizeof(place_ref_w) / sizeof(place_ref_w[0])));
        orient_len = MultiByteToWideChar(CP_UTF8, 0, actions->revolve_orient_reference, -1, orient_ref_w, (int)(sizeof(orient_ref_w) / sizeof(orient_ref_w[0])));
        if (place_len <= 0 || orient_len <= 0)
        {
            return PRO_TK_BAD_INPUTS;
        }

        CodexAppendDebugFile("stage=before_revolve_cut_json_create");
        revolve_status = CodexLoadRevolveSectionJsonFromFile(actions->revolve_profile_json_file, revolve_debug, sizeof(revolve_debug));
        if (revolve_status == PRO_TK_NO_ERROR)
        {
            revolve_status = CodexCreateRevolveCutFromNamedPlanes(
                solid,
                angle_value,
                place_ref_w,
                orient_ref_w,
                &revolve_errors,
                revolve_debug,
                sizeof(revolve_debug));
        }
        CodexClearLoadedRevolveSectionJson();
        CodexAppendDebugFile("stage=after_revolve_cut_json_create");
        if (revolve_status == PRO_TK_NO_ERROR)
        {
            char fragment[320];
            snprintf(
                fragment,
                sizeof(fragment),
                "; revolve cut succeeded ref=%s orient_ref=%s angle=%.3f section=%s",
                actions->revolve_reference,
                actions->revolve_orient_reference,
                angle_value,
                actions->revolve_profile_json_file);
            CodexAppendText(summary, summary_size, fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, summary_size, "revolve cut json", revolve_status, &revolve_errors, revolve_debug);
        }
        return revolve_status;
    }

    if (CodexActionHasValue(actions->helical_sweep_json_file) ||
        CodexActionHasValue(actions->helical_seed_path_json_file))
    {
        ProError sweep_status = PRO_TK_NO_ERROR;
        ProErrorlist sweep_errors;
        char sweep_debug[768] = "";
        int use_split_helical_seed_files = CodexActionHasValue(actions->helical_seed_path_json_file);

        memset(&sweep_errors, 0, sizeof(sweep_errors));
        CodexAppendDebugFile(
            CodexActionHasValue(actions->helical_seed_sketches)
                ? "stage=before_helical_seed_sketches"
                : CodexActionHasValue(actions->helical_sweep_minimal)
                    ? "stage=before_helical_sweep_minimal_experiment"
                : "stage=before_helical_sweep_cut_json_create");
        if (CodexActionHasValue(actions->helical_seed_sketches) && !use_split_helical_seed_files)
        {
            sweep_status = PRO_TK_BAD_INPUTS;
            CodexAppendDebugFile("helical_seed_sketches_requires_path_json_file");
        }
        else if (use_split_helical_seed_files)
        {
            if (CodexActionHasValue(actions->helical_seed_sketches))
            {
                sweep_status = CodexCreateHelicalSeedSketchesFromJsonFiles(
                    solid,
                    actions->helical_seed_path_json_file,
                    actions->helical_seed_profile_json_file,
                    &sweep_errors,
                    sweep_debug,
                    sizeof(sweep_debug));
            }
        }
        else
        {
            sweep_status = CodexLoadHelicalSweepJsonFromFile(actions->helical_sweep_json_file, sweep_debug, sizeof(sweep_debug));
            if (sweep_status == PRO_TK_NO_ERROR)
            {
                if (CodexActionHasValue(actions->helical_seed_sketches))
                {
                    sweep_status = CodexCreateHelicalSeedSketchesFromLoadedJson(
                        solid,
                        &sweep_errors,
                        sweep_debug,
                        sizeof(sweep_debug));
                }
                else if (CodexActionHasValue(actions->helical_sweep_minimal))
                {
                    sweep_status = CodexCreateMinimalSweepExperimentFromLoadedJson(
                        solid,
                        &sweep_errors,
                        sweep_debug,
                        sizeof(sweep_debug));
                }
                else
                {
                    sweep_status = CodexCreateHelicalSweepCutFromLoadedJson(
                        solid,
                        &sweep_errors,
                        sweep_debug,
                        sizeof(sweep_debug));
                }
            }
        }
        CodexClearLoadedHelicalSweepJson();
        CodexClearLoadedHelicalSeedSketchJson();
        CodexAppendDebugFile(
            CodexActionHasValue(actions->helical_seed_sketches)
                ? "stage=after_helical_seed_sketches"
                : CodexActionHasValue(actions->helical_sweep_minimal)
                    ? "stage=after_helical_sweep_minimal_experiment"
                    : "stage=after_helical_sweep_cut_json_create");
        if (sweep_status == PRO_TK_NO_ERROR)
        {
            char fragment[320];
            snprintf(
                fragment,
                sizeof(fragment),
                CodexActionHasValue(actions->helical_seed_sketches)
                    ? "; helical seed sketches succeeded path=%s profile=%s"
                    : CodexActionHasValue(actions->helical_sweep_minimal)
                        ? "; helical minimal experiment succeeded json=%s"
                        : "; helical sweep cut succeeded json=%s",
                use_split_helical_seed_files ? actions->helical_seed_path_json_file : actions->helical_sweep_json_file,
                use_split_helical_seed_files ? actions->helical_seed_profile_json_file : actions->helical_sweep_json_file);
            CodexAppendText(summary, summary_size, fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(
                summary,
                summary_size,
                CodexActionHasValue(actions->helical_seed_sketches)
                    ? "helical seed sketches"
                    : CodexActionHasValue(actions->helical_sweep_minimal) ? "helical minimal experiment" : "helical sweep cut json",
                sweep_status,
                &sweep_errors,
                sweep_debug);
        }
        return sweep_status;
    }

    if (CodexActionHasValue(actions->equation_curve_radius) ||
        CodexActionHasValue(actions->equation_curve_length) ||
        CodexActionHasValue(actions->equation_curve_pitch))
    {
        ProError curve_status = PRO_TK_NO_ERROR;
        ProErrorlist curve_errors;
        char curve_debug[768] = "";
        double radius_value = CodexActionHasValue(actions->equation_curve_radius) ? CodexActionToDouble(actions->equation_curve_radius) : 0.7;
        double length_value = CodexActionHasValue(actions->equation_curve_length) ? CodexActionToDouble(actions->equation_curve_length) : 5.1;
        double pitch_value = CodexActionHasValue(actions->equation_curve_pitch) ? CodexActionToDouble(actions->equation_curve_pitch) : 0.3;
        double param_min_value = CodexActionHasValue(actions->equation_curve_param_min) ? CodexActionToDouble(actions->equation_curve_param_min) : 0.0;
        double param_max_value = CodexActionHasValue(actions->equation_curve_param_max) ? CodexActionToDouble(actions->equation_curve_param_max) : 1.0;
        
        /* 新增参数 */
        const char *axis = CodexActionHasValue(actions->equation_curve_axis) ? actions->equation_curve_axis : "y";
        const char *handedness = CodexActionHasValue(actions->equation_curve_handedness) ? actions->equation_curve_handedness : "right";
        double start_phase_deg = CodexActionHasValue(actions->equation_curve_start_phase) ? CodexActionToDouble(actions->equation_curve_start_phase) : 0.0;
        
        /* 计算sign和phase */
        double phase = start_phase_deg * 3.14159265358979323846 / 180.0;
        double sign = (strcmp(handedness, "left") == 0) ? -1.0 : 1.0;
        
        /* 生成方程文本 */
        char equation_text[512];
        if (strcmp(axis, "y") == 0)
        {
            /* 绕Y轴: x=R*cos(...), y=L*t, z=sign*R*sin(...) */
            snprintf(equation_text, sizeof(equation_text),
                "x=%f*cos((%f/%f)*t*360+%f)\ny=%f*t\nz=%f*%f*sin((%f/%f)*t*360+%f)",
                radius_value, length_value, pitch_value, phase,
                length_value,
                sign, radius_value, length_value, pitch_value, phase);
        }
        else if (strcmp(axis, "x") == 0)
        {
            /* 绕X轴: x=L*t, y=R*cos(...), z=sign*R*sin(...) */
            snprintf(equation_text, sizeof(equation_text),
                "x=%f*t\ny=%f*cos((%f/%f)*t*360+%f)\nz=%f*%f*sin((%f/%f)*t*360+%f)",
                length_value,
                radius_value, length_value, pitch_value, phase,
                sign, radius_value, length_value, pitch_value, phase);
        }
        else
        {
            /* 绕Z轴 (默认): x=R*cos(...), y=sign*R*sin(...), z=L*t */
            snprintf(equation_text, sizeof(equation_text),
                "x=%f*cos((%f/%f)*t*360+%f)\ny=%f*%f*sin((%f/%f)*t*360+%f)\nz=%f*t",
                radius_value, length_value, pitch_value, phase,
                sign, radius_value, length_value, pitch_value, phase,
                length_value);
        }
        
        /* 打印调试日志 */
        {
            char param_log[512];
            snprintf(param_log, sizeof(param_log),
                "equation_axis=%s;equation_radius=%.3f;equation_length=%.3f;equation_pitch=%.3f;equation_handedness=%s;equation_start_phase_deg=%.3f",
                axis, radius_value, length_value, pitch_value, handedness, start_phase_deg);
            CodexAppendDebugFile(param_log);
        }
        
        {
            char eq_log[520];
            snprintf(eq_log, sizeof(eq_log), "equation_text=%s", equation_text);
            CodexAppendDebugFile(eq_log);
        }

        memset(&curve_errors, 0, sizeof(curve_errors));
        CodexAppendDebugFile("stage=before_equation_curve_create");
        curve_status = CodexCreateHelixEquationCurve(
            solid,
            actions->equation_curve_name,
            actions->equation_curve_csys,
            radius_value,
            length_value,
            pitch_value,
            param_min_value,
            param_max_value,
            axis,
            handedness,
            start_phase_deg,
            &curve_errors,
            curve_debug,
            sizeof(curve_debug));
        CodexAppendDebugFile("stage=after_equation_curve_create");
        if (curve_status == PRO_TK_NO_ERROR)
        {
            char fragment[320];
            snprintf(
                fragment,
                sizeof(fragment),
                "; equation curve succeeded name=%s csys=%s R=%.3f L=%.3f p=%.3f",
                CodexActionHasValue(actions->equation_curve_name) ? actions->equation_curve_name : "CODEX_EQ_CURVE",
                CodexActionHasValue(actions->equation_curve_csys) ? actions->equation_curve_csys : "CS0",
                radius_value,
                length_value,
                pitch_value);
            CodexAppendText(summary, summary_size, fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, summary_size, "equation curve", curve_status, &curve_errors, curve_debug);
        }
        return curve_status;
    }

    if (CodexActionHasValue(actions->eq_sweep_profile_type) || CodexActionHasValue(actions->eq_sweep_profile_radius))
    {
        ProError sweep_status = PRO_TK_NO_ERROR;
        ProErrorlist sweep_errors;
        char sweep_debug[768] = "";
        const char *sweep_profile = CodexActionHasValue(actions->eq_sweep_profile_type) ? actions->eq_sweep_profile_type : "circle";
        double sweep_radius = CodexActionHasValue(actions->eq_sweep_profile_radius) ? CodexActionToDouble(actions->eq_sweep_profile_radius) : 2.0;
        const char *sweep_place_ref = CodexActionHasValue(actions->eq_sweep_place_ref) ? actions->eq_sweep_place_ref : "TOP";
        const char *sweep_orient_ref = CodexActionHasValue(actions->eq_sweep_orient_ref) ? actions->eq_sweep_orient_ref : "RIGHT";
        const char *sweep_pivot_ref = CodexActionHasValue(actions->eq_sweep_pivot_ref) ? actions->eq_sweep_pivot_ref : "FRONT";
        int sweep_direction_flip = CodexActionHasValue(actions->sweep_direction_flip) ? CodexActionToInt(actions->sweep_direction_flip) : 0;
        int sweep_is_protrusion = 1;
        const char *sweep_operation = CodexActionHasValue(actions->eq_sweep_operation) ? actions->eq_sweep_operation : "";

        if (_stricmp(sweep_operation, "cut") == 0)
        {
            sweep_is_protrusion = 0;
        }
        else if (_stricmp(sweep_operation, "add") == 0)
        {
            sweep_is_protrusion = 1;
        }
        else if (CodexActionHasValue(actions->eq_sweep_is_protrusion))
        {
            sweep_is_protrusion = CodexActionToInt(actions->eq_sweep_is_protrusion);
        }

        memset(&sweep_errors, 0, sizeof(sweep_errors));
        CodexAppendDebugFile("stage=before_equation_curve_sweep_create");
        sweep_status = CodexCreateEquationCurveSweep(
            solid,
            sweep_profile,
            sweep_radius,
            sweep_place_ref,
            sweep_orient_ref,
            sweep_pivot_ref,
            0.0,
            sweep_direction_flip,
            sweep_is_protrusion,
            &sweep_errors,
            sweep_debug,
            sizeof(sweep_debug));
        CodexAppendDebugFile("stage=after_equation_curve_sweep_create");
        if (sweep_status == PRO_TK_NO_ERROR)
        {
            char fragment[256];
            snprintf(
                fragment,
                sizeof(fragment),
                "; equation curve sweep succeeded operation=%s profile=%s radius=%.3f",
                sweep_is_protrusion ? "add" : "cut",
                sweep_profile,
                sweep_radius);
            CodexAppendText(summary, summary_size, fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, summary_size, "equation curve sweep", sweep_status, &sweep_errors, sweep_debug);
        }
        return sweep_status;
    }

    if (CodexActionHasValue(actions->independent_section_json_file))
    {
        ProError section_status = PRO_TK_NO_ERROR;
        char section_debug[768] = "";

        CodexAppendDebugFile("stage=before_independent_open_section_create");
        section_status = CodexCreateIndependentOpenSectionFromJsonFile(
            actions->independent_section_json_file,
            actions->independent_section_name,
            section_debug,
            sizeof(section_debug));
        CodexAppendDebugFile("stage=after_independent_open_section_create");
        if (section_status == PRO_TK_NO_ERROR)
        {
            char fragment[320];
            snprintf(
                fragment,
                sizeof(fragment),
                "; independent open section succeeded json=%s name=%s",
                actions->independent_section_json_file,
                CodexActionHasValue(actions->independent_section_name) ? actions->independent_section_name : "(derived)");
            CodexAppendText(summary, summary_size, fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, summary_size, "independent open section", section_status, NULL, section_debug);
        }
        return section_status;
    }

    if (CodexActionHasValue(actions->round_radius) || CodexActionHasValue(actions->round2_radius) || CodexActionHasValue(actions->round3_radius))
    {
        ProError round_status = PRO_TK_NO_ERROR;
        ProErrorlist round_errors;
        char round_debug[768] = "";
        const char *round_label = "tertiary";
        double round_value = 0.0;

        if (CodexActionHasValue(actions->round_radius))
        {
            round_label = "primary";
            round_value = CodexActionToDouble(actions->round_radius);
        }
        else if (CodexActionHasValue(actions->round2_radius))
        {
            round_label = "secondary";
            round_value = CodexActionToDouble(actions->round2_radius);
        }
        else
        {
            round_value = CodexActionToDouble(actions->round3_radius);
        }

        memset(&round_errors, 0, sizeof(round_errors));
        CodexAppendDebugFile(
            strcmp(round_label, "primary") == 0
                ? "stage=before_primary_round_creation"
                : (strcmp(round_label, "secondary") == 0
                    ? "stage=before_secondary_round_creation"
                    : "stage=before_tertiary_round_creation"));
        CodexSetRoundRoleHint(round_label);
        round_status = CodexCreatePrimaryRoundEdges(
            solid,
            round_value,
            &round_errors,
            round_debug,
            sizeof(round_debug));
        CodexSetRoundRoleHint(NULL);
        CodexAppendDebugFile(
            strcmp(round_label, "primary") == 0
                ? "stage=after_primary_round_creation"
                : (strcmp(round_label, "secondary") == 0
                    ? "stage=after_secondary_round_creation"
                    : "stage=after_tertiary_round_creation"));
        if (round_status == PRO_TK_NO_ERROR)
        {
            char fragment[160];
            snprintf(
                fragment,
                sizeof(fragment),
                "; %s round succeeded radius=%.3f",
                round_label,
                round_value);
            CodexAppendText(summary, summary_size, fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(
                summary,
                summary_size,
                strcmp(round_label, "primary") == 0
                    ? "primary round"
                    : (strcmp(round_label, "secondary") == 0 ? "secondary round" : "tertiary round"),
                round_status,
                &round_errors,
                round_debug);
        }
        return round_status;
    }

    if (CodexActionHasValue(actions->datum_plane_reference))
    {
        double offset_value = CodexActionHasValue(actions->datum_plane_offset) ? CodexActionToDouble(actions->datum_plane_offset) : 5.0;
        int use_origin_mode = CodexActionHasValue(actions->datum_plane_mode) && _stricmp(actions->datum_plane_mode, "origin") == 0;
        wchar_t reference_name_w[64];
        char custom_plane_debug[768] = "";
        ProSelection csys_sel = NULL;
        int wide_len = 0;
        int axis_type = PRO_DTMPLN_OFF_CSYS_X;

        CodexAppendDebugFile("stage=before_named_datum_plane_create");
        memset(reference_name_w, 0, sizeof(reference_name_w));
        wide_len = MultiByteToWideChar(CP_UTF8, 0, actions->datum_plane_reference, -1, reference_name_w, (int)(sizeof(reference_name_w) / sizeof(reference_name_w[0])));
        if (wide_len <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
        }
        else if (use_origin_mode)
        {
            custom_plane_status = CodexMapNamedDatumReferenceToCsysAxis(
                actions->datum_plane_reference,
                &axis_type,
                custom_plane_debug,
                sizeof(custom_plane_debug));
            if (custom_plane_status == PRO_TK_NO_ERROR)
            {
                custom_plane_status = CodexFindNamedCsysSelection(solid, L"PRT_CSYS_DEF", &csys_sel);
            }
            if (custom_plane_status != PRO_TK_NO_ERROR || csys_sel == NULL)
            {
                if (custom_plane_status == PRO_TK_NO_ERROR)
                {
                    custom_plane_status = PRO_TK_E_NOT_FOUND;
                }
            }
            else
            {
                custom_plane_status = CodexCreateCsysOffsetDatumPlane(
                    solid,
                    csys_sel,
                    axis_type,
                    offset_value,
                    custom_plane_debug,
                    sizeof(custom_plane_debug));
            }
        }
        else
        {
            custom_plane_status = CodexCreateDatumPlaneFromNamedReference(
                solid,
                reference_name_w,
                offset_value,
                NULL,
                custom_plane_debug,
                sizeof(custom_plane_debug));
        }
        CodexAppendDebugFile("stage=after_named_datum_plane_create");
        if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            char fragment[256];
            snprintf(
                fragment,
                sizeof(fragment),
                "; datum plane created from %s offset %.3f (%s)",
                actions->datum_plane_reference,
                offset_value,
                use_origin_mode ? "origin-csys" : "plane-normal");
            CodexAppendText(summary, summary_size, fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, summary_size, "named datum plane", custom_plane_status, NULL, custom_plane_debug);
        }
        if (csys_sel != NULL) ProSelectionFree(&csys_sel);
        return custom_plane_status;
    }

    if (CodexActionHasValue(actions->datum_plane_chain_reference))
    {
        double offset1 = CodexActionHasValue(actions->datum_plane_chain_offset1) ? CodexActionToDouble(actions->datum_plane_chain_offset1) : 6.0;
        double offset2 = CodexActionHasValue(actions->datum_plane_chain_offset2) ? CodexActionToDouble(actions->datum_plane_chain_offset2) : 4.0;
        wchar_t reference_name_w[64];
        char custom_plane_debug[768] = "";
        int wide_len = 0;

        CodexAppendDebugFile("stage=before_chained_datum_plane_create");
        memset(reference_name_w, 0, sizeof(reference_name_w));
        wide_len = MultiByteToWideChar(CP_UTF8, 0, actions->datum_plane_chain_reference, -1, reference_name_w, (int)(sizeof(reference_name_w) / sizeof(reference_name_w[0])));
        if (wide_len <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
        }
        else
        {
            custom_plane_status = CodexCreateChainedOffsetDatumPlanes(
                solid,
                reference_name_w,
                offset1,
                offset2,
                custom_plane_debug,
                sizeof(custom_plane_debug));
        }
        CodexAppendDebugFile("stage=after_chained_datum_plane_create");
        if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            char fragment[256];
            snprintf(
                fragment,
                sizeof(fragment),
                "; chained datum planes created from %s offsets %.3f -> %.3f",
                actions->datum_plane_chain_reference,
                offset1,
                offset2);
            CodexAppendText(summary, summary_size, fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, summary_size, "chained datum planes", custom_plane_status, NULL, custom_plane_debug);
        }
        return custom_plane_status;
    }

    if (CodexActionHasValue(actions->save_name))
    {
        ProError save_status;
        CodexAppendDebugFile("stage=model_save_begin");
        save_status = ProMdlSave(current_model);
        {
            char save_line[96];
            snprintf(save_line, sizeof(save_line), "stage=model_save_done; status=%d(%s)", save_status, CodexErrorLabel(save_status));
            CodexAppendDebugFile(save_line);
        }
        if (save_status == PRO_TK_NO_ERROR)
        {
            char fragment[192];
            snprintf(fragment, sizeof(fragment), "; save requested%s%s", CodexActionHasValue(actions->save_name) ? " name=" : "", CodexActionHasValue(actions->save_name) ? actions->save_name : "");
            CodexAppendText(summary, summary_size, fragment);
        }
        else
        {
            char fragment[64];
            snprintf(fragment, sizeof(fragment), "; save failed(%d)", save_status);
            CodexAppendText(summary, summary_size, fragment);
        }
        return save_status;
    }

    if (CodexActionHasValue(actions->export_edges_sorted_by_y))
    {
        char edge_export_summary[256] = "";
        ProError edge_export_status = CodexWriteCurrentSolidEdgesSortedByY(solid, edge_export_summary, sizeof(edge_export_summary));
        if (edge_export_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, summary_size, edge_export_summary[0] != '\0' ? edge_export_summary : "; edges exported");
        }
        else
        {
            char fragment[96];
            snprintf(fragment, sizeof(fragment), "; export_edges_sorted_by_y failed(%d)", edge_export_status);
            CodexAppendText(summary, summary_size, fragment);
        }
        return edge_export_status;
    }

    if (CodexActionHasValue(actions->chamfer_size))
    {
        ProError chamfer_status;
        ProErrorlist chamfer_errors;
        char chamfer_debug[768] = "";
        double chamfer_value = CodexActionToDouble(actions->chamfer_size);
        memset(&chamfer_errors, 0, sizeof(chamfer_errors));
        CodexAppendDebugFile("stage=before_chamfer_creation");
        chamfer_status = CodexCreateLowestYChamferEdge(
            solid,
            chamfer_value,
            &chamfer_errors,
            chamfer_debug,
            sizeof(chamfer_debug));
        CodexAppendDebugFile("stage=after_chamfer_creation");
        if (chamfer_status == PRO_TK_NO_ERROR)
        {
            char fragment[160];
            snprintf(fragment, sizeof(fragment), "; chamfer succeeded size=%.3f", chamfer_value);
            CodexAppendText(summary, summary_size, fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, summary_size, "chamfer", chamfer_status, &chamfer_errors, chamfer_debug);
        }
        return chamfer_status;
    }

    CodexAppendText(summary, summary_size, "; sequential action skipped(no supported packaged action)");
    return PRO_TK_E_NOT_FOUND;
}

static int CodexActionHasValue(const char *value)
{
    return value != NULL && value[0] != '\0';
}

static double CodexActionToDouble(const char *value)
{
    return CodexActionHasValue(value) ? atof(value) : 0.0;
}

static int CodexActionToInt(const char *value)
{
    return CodexActionHasValue(value) ? atoi(value) : 0;
}

static void CodexAppendFeatureFailureSummary(
    char *summary,
    size_t summary_size,
    const char *prefix,
    ProError status,
    const ProErrorlist *errors,
    const char *debug_text)
{
    char fragment[128];

    if (summary == NULL || summary_size == 0 || prefix == NULL)
    {
        return;
    }

    snprintf(fragment, sizeof(fragment), "; %s failed(%d)", prefix, status);
    CodexAppendText(summary, summary_size, fragment);
    if (errors != NULL)
    {
        CodexAppendFeatureErrors(summary, summary_size, errors);
    }
    if (debug_text != NULL && debug_text[0] != '\0')
    {
        CodexAppendText(summary, summary_size, debug_text);
    }
}

typedef struct CodexFeatureHandoff
{
    ProSolid solid;
    double primary_a;
    double primary_b;
    double primary_h;
    int route_variant;
    const char *family_id;
    const char *next_capability;
} CodexFeatureHandoff;

static void CodexFeatureHandoffInit(CodexFeatureHandoff *handoff)
{
    if (handoff == NULL)
    {
        return;
    }

    memset(handoff, 0, sizeof(*handoff));
}

static ProError CodexPrepareBracketHandoff(
    ProSolid solid,
    const CodexQueuedActions *actions,
    CodexFeatureHandoff *handoff)
{
    if (actions == NULL || handoff == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    CodexFeatureHandoffInit(handoff);
    handoff->solid = solid;
    handoff->primary_a = CodexActionToDouble(actions->bracket_length);
    handoff->primary_b = CodexActionToDouble(actions->bracket_width);
    handoff->primary_h = CodexActionToDouble(actions->bracket_height);
    handoff->route_variant = CodexActionToInt(actions->bracket_ribs);
    handoff->family_id = "bracket";

    if (handoff->route_variant == 3)
    {
        handoff->next_capability = "second_staged_sketch";
    }
    else if (handoff->route_variant == 2)
    {
        handoff->next_capability = "second_placeholder";
    }
    else if (handoff->route_variant > 0)
    {
        handoff->next_capability = "bracket_rib";
    }

    if (handoff->route_variant <= 0)
    {
        return PRO_TK_E_NOT_FOUND;
    }

    return PRO_TK_NO_ERROR;
}

static ProError CodexDispatchFollowupCapability(
    const CodexFeatureHandoff *handoff,
    ProErrorlist *rib_errors,
    char *rib_debug,
    size_t rib_debug_size)
{
    ProError rib_status = PRO_TK_E_NOT_FOUND;

    if (handoff == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    if (handoff->route_variant == 3)
    {
        CodexAppendDebugFile("stage=before_second_staged_sketch_creation");
        rib_status = CodexCreateBracketSecondFeatureStagedSketch(
            handoff->solid,
            handoff->primary_a,
            handoff->primary_b,
            handoff->primary_h,
            rib_errors,
            rib_debug,
            rib_debug_size);
        CodexAppendDebugFile("stage=after_second_staged_sketch_creation");
    }
    else if (handoff->route_variant == 2)
    {
        CodexAppendDebugFile("stage=skip_second_placeholder_creation");
        CodexAppendDebugFile("second_placeholder_route=disabled_known_crash_path");
        rib_status = PRO_TK_UNSUPPORTED;
        if (rib_debug != NULL && rib_debug_size > 0)
        {
            snprintf(
                rib_debug,
                rib_debug_size,
                "; second placeholder disabled: direct non-first-feature create is a known crash path");
        }
    }
    else
    {
        CodexAppendDebugFile("stage=before_bracket_rib_creation");
        rib_status = CodexCreateBracketRibFeature(
            handoff->solid,
            handoff->primary_a,
            handoff->primary_b,
            handoff->primary_h,
            rib_errors,
            rib_debug,
            rib_debug_size);
        CodexAppendDebugFile("stage=after_bracket_rib_creation");
        {
            char rib_dispatch_line[96];
            snprintf(
                rib_dispatch_line,
                sizeof(rib_dispatch_line),
                "stage=rib_after_feature_dispatch; status=%d(%s)",
                rib_status,
                CodexErrorLabel(rib_status));
            CodexAppendDebugFile(rib_dispatch_line);
        }
    }

    return rib_status;
}

static ProError CodexRunBracketFollowupFeature(
    ProSolid solid,
    const CodexQueuedActions *actions,
    ProErrorlist *rib_errors,
    char *rib_debug,
    size_t rib_debug_size)
{
    CodexFeatureHandoff handoff;
    ProError status;

    status = CodexPrepareBracketHandoff(solid, actions, &handoff);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    return CodexDispatchFollowupCapability(&handoff, rib_errors, rib_debug, rib_debug_size);
}

static void CodexAppendBracketFollowupSummary(
    char *summary,
    size_t summary_size,
    int ribs,
    ProError rib_status,
    const ProErrorlist *rib_errors,
    const char *rib_debug)
{
    if (summary == NULL || summary_size == 0 || ribs <= 0)
    {
        return;
    }

    if (ribs == 3)
    {
        if (rib_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, summary_size, "; second staged sketch context created");
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, summary_size, "second staged sketch", rib_status, rib_errors, rib_debug);
        }
    }
    else if (ribs == 2)
    {
        if (rib_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, summary_size, "; second placeholder feature created");
        }
        else if (rib_status == PRO_TK_UNSUPPORTED)
        {
            CodexAppendText(summary, summary_size, "; second placeholder disabled");
            if (rib_debug != NULL && rib_debug[0] != '\0')
            {
                CodexAppendText(summary, summary_size, rib_debug);
            }
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, summary_size, "second placeholder", rib_status, rib_errors, rib_debug);
        }
    }
    else if (rib_status == PRO_TK_NO_ERROR)
    {
        CodexAppendText(summary, summary_size, "; bracket ribs created");
    }
    else if (rib_status == PRO_TK_UNSUPPORTED && rib_debug != NULL && strstr(rib_debug, "rib_create_skipped_for_safety") != NULL)
    {
        CodexAppendText(summary, summary_size, "; bracket ribs skipped for safety");
        CodexAppendText(summary, summary_size, rib_debug);
    }
    else
    {
        CodexAppendFeatureFailureSummary(summary, summary_size, "bracket ribs", rib_status, rib_errors, rib_debug);
    }
}

static int CodexExecutePendingJobCommand(uiCmdCmdId command, uiCmdValue *p_value, void *p_push_command_data)
{
    FILE *file = fopen(CODEX_ACTIONS_FILE, "r");
    CodexQueuedActions actions;
    char queued_lines[128][512];
    int queued_line_count = 0;
    char active_part_name[128] = "";
    char summary[512] = "";
    char debug_report[2048] = "";
    ProSolid solid;
    ProError status;
    ProError block_status = PRO_TK_E_NOT_FOUND;
    ProError phone_status = PRO_TK_E_NOT_FOUND;
    ProError rib_status = PRO_TK_E_NOT_FOUND;
    ProError hole_status = PRO_TK_E_NOT_FOUND;
    ProError slot_status = PRO_TK_E_NOT_FOUND;
    ProError analysis_status = PRO_TK_E_NOT_FOUND;
    ProError round_status = PRO_TK_E_NOT_FOUND;
    ProError save_status = PRO_TK_E_NOT_FOUND;
    ProError custom_plane_status = PRO_TK_E_NOT_FOUND;
    ProErrorlist block_errors;
    ProErrorlist phone_errors;
    ProErrorlist rib_errors;
    ProErrorlist hole_errors;
    ProErrorlist slot_errors;
    ProErrorlist round_errors;
    CodexSolidGeoReport geo_report;
    CodexExecutionMode exec_mode;
    ProMdl current_model;
    ProName current_model_name;
    ProMdlType current_model_type = PRO_MDL_UNUSED;
    wchar_t message[PRO_LINE_SIZE];
    char block_debug[768] = "";
    char phone_debug[768] = "";
    char rib_debug[768] = "";
    char hole_debug[768] = "";
    char slot_debug[768] = "";
    char round_debug[768] = "";
    char custom_plane_debug[768] = "";
    char followup_cut_debug[768] = "";
    ProSelection custom_place_plane_sel = NULL;
    ProSelection custom_orient_plane_sel = NULL;
    ProSelection custom_aux_plane_sel = NULL;
    ProSelection preflight_seed_place = NULL;
    ProSelection preflight_seed_orient = NULL;
    ProSelection preflight_seed_aux = NULL;

    memset(&block_errors, 0, sizeof(block_errors));
    memset(&phone_errors, 0, sizeof(phone_errors));
    memset(&rib_errors, 0, sizeof(rib_errors));
    memset(&hole_errors, 0, sizeof(hole_errors));
    memset(&slot_errors, 0, sizeof(slot_errors));
    memset(&round_errors, 0, sizeof(round_errors));
    CodexResetAnalysisState(&geo_report);
    CodexQueuedActionsInit(&actions);
    CodexResetDebugFile("mode=execute_pending_job");

    if (file == NULL)
    {
        CodexWriteDebugFile("No pending action list found.");
        CodexShowMessage(L"No pending action list found.");
        CodexAppendDebugFile("stage=execute_pending_job_return");
        return 0;
    }

    while (queued_line_count < (int)(sizeof(queued_lines) / sizeof(queued_lines[0])) &&
           fgets(queued_lines[queued_line_count], sizeof(queued_lines[queued_line_count]), file) != NULL)
    {
        if (queued_lines[queued_line_count][0] == '\0' ||
            queued_lines[queued_line_count][0] == '\n' ||
            queued_lines[queued_line_count][0] == '\r')
        {
            continue;
        }
        ++queued_line_count;
    }

    fclose(file);

    CodexQueuedActionsInit(&actions);
    {
        int queued_index;
        for (queued_index = 0; queued_index < queued_line_count; ++queued_index)
        {
            CodexQueuedActionsConsumeLine(&actions, queued_lines[queued_index]);
        }
    }

    summary[0] = '\0';
    exec_mode = CodexDetermineExecutionMode(&actions);
    if (exec_mode == CODEX_EXEC_MODE_ANALYZE_ONLY)
    {
        CodexAppendDebugFile("execution_mode=analyze_only");
    }
    else if (exec_mode == CODEX_EXEC_MODE_ANALYZE_THEN_BUILD)
    {
        CodexAppendDebugFile("execution_mode=analyze_then_build");
    }
    else
    {
        CodexAppendDebugFile("execution_mode=build_only");
    }

    status = ProMdlCurrentGet(&current_model);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexWriteDebugFile("No active model. Please open or create a part first.");
        CodexShowMessage(L"No active model. Please open or create a part first.");
        CodexAppendDebugFile("stage=execute_pending_job_return");
        return 0;
    }

    status = ProMdlTypeGet(current_model, &current_model_type);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexWriteDebugFile("Failed to read current model type.");
        CodexShowMessage(L"Failed to read current model type.");
        CodexAppendDebugFile("stage=execute_pending_job_return");
        return 0;
    }

    if (current_model_type != PRO_MDL_PART)
    {
        swprintf(
            message,
            PRO_LINE_SIZE,
            L"Current model is %ls. Please activate a PART first.",
            CodexModelTypeLabel(current_model_type));
        CodexShowMessage(message);
        {
            char debug_line[256];
            snprintf(debug_line, sizeof(debug_line), "Current model is not PART: %ls", CodexModelTypeLabel(current_model_type));
            CodexWriteDebugFile(debug_line);
        }
        CodexAppendDebugFile("stage=execute_pending_job_return");
        return 0;
    }

    status = ProMdlNameGet(current_model, current_model_name);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexWriteDebugFile("Current part found, but name lookup failed.");
        CodexShowMessage(L"Current part found, but name lookup failed.");
        CodexAppendDebugFile("stage=execute_pending_job_return");
        return 0;
    }

    ProWstringToString(active_part_name, current_model_name);
    solid = (ProSolid)current_model;

    if (queued_line_count >= 1 && CodexQueuedLinesAreSequentialCompatible(queued_lines, queued_line_count))
    {
        int queued_index;
        char sequential_summary[2048] = "";
        wchar_t sequential_message[PRO_LINE_SIZE];
        sequential_summary[0] = '\0';

        for (queued_index = 0; queued_index < queued_line_count; ++queued_index)
        {
            CodexQueuedActions line_actions;
            char action_name[64] = "";
            char line_debug[640] = "";

            CodexQueuedActionsInit(&line_actions);
            CodexQueuedActionsConsumeLine(&line_actions, queued_lines[queued_index]);
            CodexExtractActionNameFromLine(queued_lines[queued_index], action_name, sizeof(action_name));
            snprintf(line_debug, sizeof(line_debug), "sequential_action[%d]=%s", queued_index + 1, action_name[0] != '\0' ? action_name : "(unknown)");
            CodexAppendDebugFile(line_debug);
            CodexExecuteSequentialPackagedAction(current_model, solid, &line_actions, queued_index + 1, sequential_summary, sizeof(sequential_summary));
        }

        if (sequential_summary[0] == '\0')
        {
            strncpy(sequential_summary, "sequential queue finished; no packaged actions executed", sizeof(sequential_summary) - 1);
            sequential_summary[sizeof(sequential_summary) - 1] = '\0';
        }

        snprintf(
            debug_report,
            sizeof(debug_report),
            "part=%s\nsummary=%s\nmode=sequential_packaged_queue\nline_count=%d\n",
            active_part_name,
            sequential_summary,
            queued_line_count);
        CodexAppendDebugFile("----summary----");
        CodexAppendDebugFile(debug_report);
        CodexAppendDebugFile("stage=execute_pending_job_return");
        swprintf(sequential_message, PRO_LINE_SIZE, L"%S: %S. Full log: last_run_debug.txt", active_part_name, sequential_summary);
        CodexShowMessage(sequential_message);
        return 0;
    }

    if (CodexActionHasValue(actions.part_name) && _stricmp(actions.part_name, active_part_name) != 0)
    {
        char fragment[192];
        snprintf(
            fragment,
            sizeof(fragment),
            "using active part %s instead of queued %s",
            active_part_name,
            actions.part_name);
        CodexAppendText(summary, sizeof(summary), fragment);
    }
    else
    {
        char fragment[160];
        snprintf(fragment, sizeof(fragment), "using active part %s", active_part_name);
        CodexAppendText(summary, sizeof(summary), fragment);
    }
    {
        char debug_header[256];
        snprintf(
            debug_header,
            sizeof(debug_header),
            "part=%s; requested=%s; analyze=%s; datum_mode=%s; datum_ref=%s; datum_offset=%s; datum_chain_ref=%s; datum_chain_offsets=%s,%s; sketch_profile=%s; sketch_ref=%s; sketch_offsets=%s,%s; sketch_size=%sx%s; extrude_profile=%s; extrude_ref=%s; extrude_offsets=%s,%s; extrude_size=%sx%sx%s; plane_block_ref=%s; plane_block_offsets=%s,%s; plane_block_size=%sx%sx%s; custom_planes=%s; custom_place=%s; custom_orient=%s; custom_aux=%s; bracket=%sx%sx%s;ribs=%s; phone=%sx%sx%s;camera=%sx%sx%s; lshape=%sx%sx%s; block=%sx%sx%s; cylinder=%sx%s; hole=%s; slot=%sx%s",
            active_part_name,
            CodexActionHasValue(actions.part_name) ? actions.part_name : "(none)",
            CodexActionHasValue(actions.analyze_current_solid) ? actions.analyze_current_solid : "0",
            CodexActionHasValue(actions.datum_plane_mode) ? actions.datum_plane_mode : "(none)",
            CodexActionHasValue(actions.datum_plane_reference) ? actions.datum_plane_reference : "(none)",
            CodexActionHasValue(actions.datum_plane_offset) ? actions.datum_plane_offset : "(default:5)",
            CodexActionHasValue(actions.datum_plane_chain_reference) ? actions.datum_plane_chain_reference : "(none)",
            CodexActionHasValue(actions.datum_plane_chain_offset1) ? actions.datum_plane_chain_offset1 : "(default:6)",
            CodexActionHasValue(actions.datum_plane_chain_offset2) ? actions.datum_plane_chain_offset2 : "(default:4)",
            CodexActionHasValue(actions.sketch_profile) ? actions.sketch_profile : "(none)",
            CodexActionHasValue(actions.sketch_reference) ? actions.sketch_reference : "(none)",
            CodexActionHasValue(actions.sketch_offset) ? actions.sketch_offset : "(default:6)",
            CodexActionHasValue(actions.sketch_orient_offset) ? actions.sketch_orient_offset : "(default:10)",
            CodexActionHasValue(actions.sketch_length) ? actions.sketch_length : "(none)",
            CodexActionHasValue(actions.sketch_width) ? actions.sketch_width : "(none)",
            CodexActionHasValue(actions.extrude_profile) ? actions.extrude_profile : "(none)",
            CodexActionHasValue(actions.extrude_reference) ? actions.extrude_reference : "(none)",
            CodexActionHasValue(actions.extrude_offset) ? actions.extrude_offset : "(default:6)",
            CodexActionHasValue(actions.extrude_orient_offset) ? actions.extrude_orient_offset : "(default:10)",
            CodexActionHasValue(actions.extrude_length) ? actions.extrude_length : "(none)",
            CodexActionHasValue(actions.extrude_width) ? actions.extrude_width : "(none)",
            CodexActionHasValue(actions.extrude_height) ? actions.extrude_height : "(none)",
            CodexActionHasValue(actions.plane_block_reference) ? actions.plane_block_reference : "(none)",
            CodexActionHasValue(actions.plane_block_offset) ? actions.plane_block_offset : "(default:6)",
            CodexActionHasValue(actions.plane_block_orient_offset) ? actions.plane_block_orient_offset : "(default:10)",
            CodexActionHasValue(actions.plane_block_length) ? actions.plane_block_length : "(none)",
            CodexActionHasValue(actions.plane_block_width) ? actions.plane_block_width : "(none)",
            CodexActionHasValue(actions.plane_block_height) ? actions.plane_block_height : "(none)",
            CodexActionHasValue(actions.test_custom_planes) ? actions.test_custom_planes : "0",
            CodexActionHasValue(actions.test_custom_plane_place) ? actions.test_custom_plane_place : "0",
            CodexActionHasValue(actions.test_custom_plane_orient) ? actions.test_custom_plane_orient : "0",
            CodexActionHasValue(actions.test_custom_plane_aux) ? actions.test_custom_plane_aux : "0",
            CodexActionHasValue(actions.bracket_length) ? actions.bracket_length : "(none)",
            CodexActionHasValue(actions.bracket_width) ? actions.bracket_width : "(none)",
            CodexActionHasValue(actions.bracket_height) ? actions.bracket_height : "(none)",
            CodexActionHasValue(actions.bracket_ribs) ? actions.bracket_ribs : "0",
            CodexActionHasValue(actions.phone_length) ? actions.phone_length : "(none)",
            CodexActionHasValue(actions.phone_width) ? actions.phone_width : "(none)",
            CodexActionHasValue(actions.phone_thickness) ? actions.phone_thickness : "(none)",
            CodexActionHasValue(actions.phone_camera_length) ? actions.phone_camera_length : "(none)",
            CodexActionHasValue(actions.phone_camera_width) ? actions.phone_camera_width : "(none)",
            CodexActionHasValue(actions.phone_camera_height) ? actions.phone_camera_height : "(none)",
            CodexActionHasValue(actions.l_length) ? actions.l_length : "(none)",
            CodexActionHasValue(actions.l_width) ? actions.l_width : "(none)",
            CodexActionHasValue(actions.l_height) ? actions.l_height : "(none)",
            CodexActionHasValue(actions.block_length) ? actions.block_length : "(none)",
            CodexActionHasValue(actions.block_width) ? actions.block_width : "(none)",
            CodexActionHasValue(actions.block_height) ? actions.block_height : "(none)",
            CodexActionHasValue(actions.cylinder_diameter) ? actions.cylinder_diameter : "(none)",
            CodexActionHasValue(actions.cylinder_height) ? actions.cylinder_height : "(none)",
            CodexActionHasValue(actions.hole_diameter) ? actions.hole_diameter : "(none)",
            CodexActionHasValue(actions.slot_length) ? actions.slot_length : "(none)",
            CodexActionHasValue(actions.slot_width) ? actions.slot_width : "(none)");
        CodexAppendDebugFile(debug_header);
    }

    if (exec_mode == CODEX_EXEC_MODE_ANALYZE_ONLY || exec_mode == CODEX_EXEC_MODE_ANALYZE_THEN_BUILD)
    {
        CodexAppendDebugFile("stage=before_solid_analysis");
        analysis_status = CodexAnalyzeCurrentSolid(solid, active_part_name, &geo_report);
        CodexAppendDebugFile("stage=after_solid_analysis");
        if (analysis_status == PRO_TK_NO_ERROR)
        {
            char fragment[192];
            snprintf(
                fragment,
                sizeof(fragment),
                "; solid analyzed (planes=%d, largest_plane=%d, global_edges=%d)",
                geo_report.planar_surface_count,
                geo_report.largest_plane_found,
                geo_report.projection_global_edge_pool_count);
            CodexAppendText(summary, sizeof(summary), fragment);
        }
        else
        {
            CodexAppendText(summary, sizeof(summary), "; solid analysis failed");
        }
    }

    if (exec_mode == CODEX_EXEC_MODE_ANALYZE_ONLY)
    {
        CodexAppendDebugFile("stage=skip_build_due_to_analyze_only_mode");
    }
    else if (CodexActionHasValue(actions.extrude_profile_json_file))
    {
        const char *place_ref_src = CodexActionHasValue(actions.extrude_reference) ? actions.extrude_reference : "FRONT";
        const char *orient_ref_src = CodexActionHasValue(actions.extrude_orient_reference) ? actions.extrude_orient_reference : "TOP";
        double place_offset = CodexActionHasValue(actions.extrude_offset) ? CodexActionToDouble(actions.extrude_offset) : 6.0;
        double orient_offset = CodexActionHasValue(actions.extrude_orient_offset) ? CodexActionToDouble(actions.extrude_orient_offset) : 10.0;
        double height = CodexActionHasValue(actions.extrude_height) ? CodexActionToDouble(actions.extrude_height) : 20.0;
        wchar_t place_ref_w[64];
        wchar_t orient_ref_w[64];
        char create_place_log[512] = "";
        char create_orient_log[512] = "";
        char extrude_log[768] = "";
        ProErrorlist local_errors;

        memset(place_ref_w, 0, sizeof(place_ref_w));
        memset(orient_ref_w, 0, sizeof(orient_ref_w));
        memset(&local_errors, 0, sizeof(local_errors));
        CodexClearLoadedProfileJson();

        CodexAppendDebugFile("stage=before_plane_plus_profile_json_extrude_create");
        custom_plane_status = CodexLoadProfileJsonFromFile(
            actions.extrude_profile_json_file,
            extrude_log,
            sizeof(extrude_log));
        if (custom_plane_status == PRO_TK_NO_ERROR &&
            MultiByteToWideChar(CP_UTF8, 0, place_ref_src, -1, place_ref_w, (int)(sizeof(place_ref_w) / sizeof(place_ref_w[0]))) <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
            CodexAppendDebugFile("plane_plus_profile_json_place_reference_utf8_to_wide_failed");
        }
        else if (custom_plane_status == PRO_TK_NO_ERROR &&
            MultiByteToWideChar(CP_UTF8, 0, orient_ref_src, -1, orient_ref_w, (int)(sizeof(orient_ref_w) / sizeof(orient_ref_w[0]))) <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
            CodexAppendDebugFile("plane_plus_profile_json_orient_reference_utf8_to_wide_failed");
        }
        else if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            custom_plane_status = CodexCreateDatumPlaneFromNamedReference(
                solid,
                place_ref_w,
                place_offset,
                L"CDEX_EXTRUDE_PLACE",
                create_place_log,
                sizeof(create_place_log));
            if (custom_plane_status == PRO_TK_NO_ERROR)
            {
                block_status = CodexCreateProfileJsonSketchCurveOnNamedPlanes(
                    solid,
                    height,
                    L"CDEX_EXTRUDE_PLACE",
                    orient_ref_w,
                    &local_errors,
                    extrude_log,
                    sizeof(extrude_log));
                custom_plane_status = block_status;
            }
        }
        CodexAppendDebugFile("stage=after_plane_plus_profile_json_extrude_create");
        if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            char fragment[320];
            snprintf(
                fragment,
                sizeof(fragment),
                "; plane+profile_json extrude succeeded file=%s ref=%s place=%.3f orient_ref=%s orient_offset=%.3f height=%.3f",
                actions.extrude_profile_json_file,
                place_ref_src,
                place_offset,
                orient_ref_src,
                orient_offset,
                height);
            CodexAppendText(summary, sizeof(summary), fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "plane plus profile_json extrude", custom_plane_status, &local_errors, extrude_log[0] != '\0' ? extrude_log : create_orient_log[0] != '\0' ? create_orient_log : create_place_log);
        }
        CodexClearLoadedProfileJson();
    }
    else if (CodexActionHasValue(actions.sketch_reference))
    {
        const char *sketch_profile = CodexActionHasValue(actions.sketch_profile) ? actions.sketch_profile : "rectangle";
        const char *place_ref_src = actions.sketch_reference;
        const char *orient_ref_src = CodexActionHasValue(actions.sketch_orient_reference) ? actions.sketch_orient_reference : "TOP";
        double place_offset = CodexActionHasValue(actions.sketch_offset) ? CodexActionToDouble(actions.sketch_offset) : 6.0;
        double orient_offset = CodexActionHasValue(actions.sketch_orient_offset) ? CodexActionToDouble(actions.sketch_orient_offset) : 10.0;
        double length = CodexActionHasValue(actions.sketch_length) ? CodexActionToDouble(actions.sketch_length) : 80.0;
        double width = CodexActionHasValue(actions.sketch_width) ? CodexActionToDouble(actions.sketch_width) : 50.0;
        wchar_t place_ref_w[64];
        wchar_t orient_ref_w[64];
        char create_place_log[512] = "";
        char create_orient_log[512] = "";
        char sketch_log[768] = "";
        ProErrorlist local_errors;

        memset(place_ref_w, 0, sizeof(place_ref_w));
        memset(orient_ref_w, 0, sizeof(orient_ref_w));
        memset(&local_errors, 0, sizeof(local_errors));

        CodexAppendDebugFile("stage=before_plane_sketch_create");
        if (_stricmp(sketch_profile, "rectangle") != 0)
        {
            custom_plane_status = PRO_TK_UNSUPPORTED;
            snprintf(sketch_log, sizeof(sketch_log), "; unsupported sketch profile=%s; current packaged sketch interface supports rectangle only", sketch_profile);
        }
        else if (MultiByteToWideChar(CP_UTF8, 0, place_ref_src, -1, place_ref_w, (int)(sizeof(place_ref_w) / sizeof(place_ref_w[0]))) <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
            CodexAppendDebugFile("plane_sketch_place_reference_utf8_to_wide_failed");
        }
        else if (MultiByteToWideChar(CP_UTF8, 0, orient_ref_src, -1, orient_ref_w, (int)(sizeof(orient_ref_w) / sizeof(orient_ref_w[0]))) <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
            CodexAppendDebugFile("plane_sketch_orient_reference_utf8_to_wide_failed");
        }
        else
        {
            custom_plane_status = CodexCreateDatumPlaneFromNamedReference(
                solid,
                place_ref_w,
                place_offset,
                L"CDEX_SKETCH_PLACE_ONLY",
                create_place_log,
                sizeof(create_place_log));
            if (custom_plane_status == PRO_TK_NO_ERROR)
            {
                custom_plane_status = CodexCreateDatumPlaneFromNamedReference(
                    solid,
                    orient_ref_w,
                    orient_offset,
                    L"CDEX_SKETCH_ORIENT_ONLY",
                    create_orient_log,
                    sizeof(create_orient_log));
            }
            if (custom_plane_status == PRO_TK_NO_ERROR)
            {
                custom_plane_status = CodexCreateRectangleSketchOnlyOnNamedPlanes(
                    solid,
                    length,
                    width,
                    L"CDEX_SKETCH_PLACE_ONLY",
                    L"CDEX_SKETCH_ORIENT_ONLY",
                    &local_errors,
                    sketch_log,
                    sizeof(sketch_log));
            }
        }
        CodexAppendDebugFile("stage=after_plane_sketch_create");
        if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            char fragment[256];
            snprintf(
                fragment,
                sizeof(fragment),
                "; plane sketch created profile=%s ref=%s place=%.3f orient=%.3f size=%.3fx%.3f",
                sketch_profile,
                place_ref_src,
                place_offset,
                orient_offset,
                length,
                width);
            CodexAppendText(summary, sizeof(summary), fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "plane sketch", custom_plane_status, &local_errors, sketch_log[0] != '\0' ? sketch_log : create_orient_log[0] != '\0' ? create_orient_log : create_place_log);
        }
    }
    else if (CodexActionHasValue(actions.datum_plane_chain_reference))
    {
        double offset1 = CodexActionHasValue(actions.datum_plane_chain_offset1) ? CodexActionToDouble(actions.datum_plane_chain_offset1) : 6.0;
        double offset2 = CodexActionHasValue(actions.datum_plane_chain_offset2) ? CodexActionToDouble(actions.datum_plane_chain_offset2) : 4.0;
        wchar_t reference_name_w[64];
        int wide_len = 0;

        CodexAppendDebugFile("stage=before_chained_datum_plane_create");
        memset(reference_name_w, 0, sizeof(reference_name_w));
        wide_len = MultiByteToWideChar(CP_UTF8, 0, actions.datum_plane_chain_reference, -1, reference_name_w, (int)(sizeof(reference_name_w) / sizeof(reference_name_w[0])));
        if (wide_len <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
            CodexAppendDebugFile("chained_datum_plane_reference_utf8_to_wide_failed");
        }
        else
        {
            custom_plane_status = CodexCreateChainedOffsetDatumPlanes(
                solid,
                reference_name_w,
                offset1,
                offset2,
                custom_plane_debug,
                sizeof(custom_plane_debug));
        }
        CodexAppendDebugFile("stage=after_chained_datum_plane_create");
        if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            char fragment[256];
            snprintf(
                fragment,
                sizeof(fragment),
                "; chained datum planes created from %s offsets %.3f -> %.3f",
                actions.datum_plane_chain_reference,
                offset1,
                offset2);
            CodexAppendText(summary, sizeof(summary), fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "chained datum planes", custom_plane_status, NULL, custom_plane_debug);
        }
    }
    else if (CodexActionHasValue(actions.extrude_reference) || CodexActionHasValue(actions.plane_block_reference))
    {
        const char *extrude_profile = CodexActionHasValue(actions.extrude_profile) ? actions.extrude_profile : "rectangle";
        const char *place_ref_src = CodexActionHasValue(actions.extrude_reference) ? actions.extrude_reference : actions.plane_block_reference;
        const char *orient_ref_src = CodexActionHasValue(actions.extrude_orient_reference) ? actions.extrude_orient_reference : (CodexActionHasValue(actions.plane_block_orient_reference) ? actions.plane_block_orient_reference : "TOP");
        double place_offset = CodexActionHasValue(actions.extrude_offset) ? CodexActionToDouble(actions.extrude_offset) : (CodexActionHasValue(actions.plane_block_offset) ? CodexActionToDouble(actions.plane_block_offset) : 6.0);
        double orient_offset = CodexActionHasValue(actions.extrude_orient_offset) ? CodexActionToDouble(actions.extrude_orient_offset) : (CodexActionHasValue(actions.plane_block_orient_offset) ? CodexActionToDouble(actions.plane_block_orient_offset) : 10.0);
        double length = CodexActionHasValue(actions.extrude_length) ? CodexActionToDouble(actions.extrude_length) : (CodexActionHasValue(actions.plane_block_length) ? CodexActionToDouble(actions.plane_block_length) : 80.0);
        double width = CodexActionHasValue(actions.extrude_width) ? CodexActionToDouble(actions.extrude_width) : (CodexActionHasValue(actions.plane_block_width) ? CodexActionToDouble(actions.plane_block_width) : 50.0);
        double height = CodexActionHasValue(actions.extrude_height) ? CodexActionToDouble(actions.extrude_height) : (CodexActionHasValue(actions.plane_block_height) ? CodexActionToDouble(actions.plane_block_height) : 20.0);
        int extrude_std_direction = 1;
        int extrude_material_side = 0;
        wchar_t place_ref_w[64];
        wchar_t orient_ref_w[64];
        char create_place_log[512] = "";
        char create_orient_log[512] = "";
        char extrude_log[768] = "";
        ProErrorlist local_errors;

        memset(place_ref_w, 0, sizeof(place_ref_w));
        memset(orient_ref_w, 0, sizeof(orient_ref_w));
        memset(&local_errors, 0, sizeof(local_errors));
        if (CodexActionHasValue(actions.extrude_direction))
        {
            if (strcmp(actions.extrude_direction, "-1") == 0 || _stricmp(actions.extrude_direction, "negative") == 0 || _stricmp(actions.extrude_direction, "reverse") == 0)
            {
                extrude_std_direction = -1;
            }
            else if (strcmp(actions.extrude_direction, "1") == 0 || _stricmp(actions.extrude_direction, "positive") == 0 || _stricmp(actions.extrude_direction, "forward") == 0)
            {
                extrude_std_direction = 1;
            }
        }
        if (CodexActionHasValue(actions.extrude_material_side))
        {
            extrude_material_side = atoi(actions.extrude_material_side);
        }

        CodexAppendDebugFile("stage=before_plane_plus_extrude_create");
        if (_stricmp(extrude_profile, "rectangle") != 0 && _stricmp(extrude_profile, "circle") != 0)
        {
            custom_plane_status = PRO_TK_UNSUPPORTED;
            snprintf(extrude_log, sizeof(extrude_log), "; unsupported extrude profile=%s; current packaged interface supports rectangle/circle only", extrude_profile);
        }
        else if (MultiByteToWideChar(CP_UTF8, 0, place_ref_src, -1, place_ref_w, (int)(sizeof(place_ref_w) / sizeof(place_ref_w[0]))) <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
            CodexAppendDebugFile("plane_plus_extrude_place_reference_utf8_to_wide_failed");
        }
        else
        {
            if (MultiByteToWideChar(CP_UTF8, 0, orient_ref_src, -1, orient_ref_w, (int)(sizeof(orient_ref_w) / sizeof(orient_ref_w[0]))) <= 0)
            {
                custom_plane_status = PRO_TK_BAD_INPUTS;
                CodexAppendDebugFile("plane_plus_extrude_orient_reference_utf8_to_wide_failed");
            }
            else
            {
                custom_plane_status = CodexCreateDatumPlaneFromNamedReference(
                    solid,
                    place_ref_w,
                    place_offset,
                    L"CDEX_EXTRUDE_PLACE",
                    create_place_log,
                    sizeof(create_place_log));
                if (custom_plane_status == PRO_TK_NO_ERROR)
                {
                    if (_stricmp(extrude_profile, "circle") == 0)
                    {
                        block_status = CodexCreateCircleSketchProtrusionOnNamedPlanes(
                            solid,
                            length,
                            height,
                            L"CDEX_EXTRUDE_PLACE",
                            orient_ref_w,
                            extrude_std_direction,
                            extrude_material_side,
                            &local_errors,
                            extrude_log,
                            sizeof(extrude_log));
                    }
                    else
                    {
                        block_status = CodexCreateRectangleSketchProtrusionOnNamedPlanes(
                            solid,
                            length,
                            width,
                            height,
                            L"CDEX_EXTRUDE_PLACE",
                            place_ref_w,
                            orient_ref_w,
                            &local_errors,
                            extrude_log,
                            sizeof(extrude_log));
                    }
                    custom_plane_status = block_status;
                }
            }
        }
        CodexAppendDebugFile("stage=after_plane_plus_extrude_create");
        if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            char fragment[256];
            snprintf(
                fragment,
                sizeof(fragment),
                "; plane+extrude succeeded profile=%s ref=%s place=%.3f orient_ref=%s orient_offset=%.3f size=%.3fx%.3fx%.3f",
                extrude_profile,
                place_ref_src,
                place_offset,
                orient_ref_src,
                orient_offset,
                length,
                width,
                height);
            CodexAppendText(summary, sizeof(summary), fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "plane plus extrude", custom_plane_status, &local_errors, extrude_log[0] != '\0' ? extrude_log : create_orient_log[0] != '\0' ? create_orient_log : create_place_log);
        }
    }
    else if (CodexActionHasValue(actions.datum_plane_reference))
    {
        double offset_value = CodexActionHasValue(actions.datum_plane_offset) ? CodexActionToDouble(actions.datum_plane_offset) : 5.0;
        wchar_t reference_name_w[64];
        int wide_len = 0;
        int axis_type = PRO_DTMPLN_OFF_CSYS_X;
        char axis_log[128] = "";
        ProSelection csys_sel = NULL;
        int use_origin_mode = (CodexActionHasValue(actions.datum_plane_mode) && _stricmp(actions.datum_plane_mode, "origin") == 0);
        CodexAppendDebugFile("stage=before_named_datum_plane_create");
        if (use_origin_mode)
        {
            custom_plane_status = CodexMapNamedDatumReferenceToCsysAxis(
                actions.datum_plane_reference,
                &axis_type,
                axis_log,
                sizeof(axis_log));
            if (custom_plane_status == PRO_TK_NO_ERROR)
            {
                CodexAppendDebugFile(axis_log);
                custom_plane_status = CodexFindNamedCsysSelection(solid, L"PRT_CSYS_DEF", &csys_sel);
                {
                    char csys_log[128];
                    snprintf(
                        csys_log,
                        sizeof(csys_log),
                        "named_datum_plane_find_csys=%d(%s)",
                        custom_plane_status,
                        CodexErrorLabel(custom_plane_status));
                    CodexAppendDebugFile(csys_log);
                }
            }
            if (custom_plane_status == PRO_TK_NO_ERROR)
            {
                custom_plane_status = CodexCreateCsysOffsetDatumPlane(
                    solid,
                    csys_sel,
                    axis_type,
                    offset_value,
                    custom_plane_debug,
                    sizeof(custom_plane_debug));
            }
        }
        else
        {
            memset(reference_name_w, 0, sizeof(reference_name_w));
            wide_len = MultiByteToWideChar(CP_UTF8, 0, actions.datum_plane_reference, -1, reference_name_w, (int)(sizeof(reference_name_w) / sizeof(reference_name_w[0])));
            if (wide_len <= 0)
            {
                custom_plane_status = PRO_TK_BAD_INPUTS;
                CodexAppendDebugFile("named_datum_plane_reference_utf8_to_wide_failed");
            }
            else
            {
                custom_plane_status = CodexCreateDatumPlaneFromNamedReference(
                    solid,
                    reference_name_w,
                    offset_value,
                    L"CDEX_PLANE_OFFSET_DTMPLN",
                    custom_plane_debug,
                    sizeof(custom_plane_debug));
            }
        }
        if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            char ok_log[160];
            snprintf(
                ok_log,
                sizeof(ok_log),
                "named_datum_plane_reference=%s;offset=%.3f;mode=%s",
                actions.datum_plane_reference,
                offset_value,
                use_origin_mode ? "origin" : "plane");
            CodexAppendDebugFile(ok_log);
        }
        CodexAppendDebugFile("stage=after_named_datum_plane_create");
        if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            char fragment[256];
            snprintf(
                fragment,
                sizeof(fragment),
                "; datum plane created from %s offset %.3f (%s)",
                actions.datum_plane_reference,
                offset_value,
                use_origin_mode ? "origin-csys" : "plane-normal");
            CodexAppendText(summary, sizeof(summary), fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "named datum plane", custom_plane_status, NULL, custom_plane_debug);
        }
        if (csys_sel != NULL) ProSelectionFree(&csys_sel);
    }
    else if (CodexActionHasValue(actions.test_custom_planes))
    {
        CodexAppendDebugFile("stage=before_custom_plane_test");
        custom_plane_status = CodexCustomPlanePreflight(
            solid,
            &preflight_seed_place,
            &preflight_seed_orient,
            &preflight_seed_aux,
            custom_plane_debug,
            sizeof(custom_plane_debug));
        CodexAppendDebugFile("stage=after_custom_plane_test");
        if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, sizeof(summary), "; custom plane preflight passed");
        }
        else
        {
            char fragment[256];
            snprintf(fragment, sizeof(fragment), "; custom plane preflight failed(%d)", custom_plane_status);
            CodexAppendText(summary, sizeof(summary), fragment);
            if (custom_plane_debug[0] != '\0')
            {
                CodexAppendText(summary, sizeof(summary), "; ");
                CodexAppendText(summary, sizeof(summary), custom_plane_debug);
            }
        }
    }
    else if (CodexActionHasValue(actions.test_custom_plane_place))
    {
        CodexAppendDebugFile("stage=before_custom_place_plane_test");
        custom_plane_status = CodexCreateDatumPlaneFromNamedReference(
            solid,
            L"FRONT",
            5.0,
            L"CDEX_SKETCH_PLACE",
            custom_plane_debug,
            sizeof(custom_plane_debug));
        if (custom_plane_status != PRO_TK_NO_ERROR)
        {
            CodexAppendDebugFile("custom_place_branch=fallback_default_plane_begin");
            custom_plane_status = CodexCreateDefaultDatumPlane(
                solid,
                PRO_DTMPLN_DEF_X,
                custom_plane_debug,
                sizeof(custom_plane_debug));
            {
                char fallback_line[160];
                snprintf(
                    fallback_line,
                    sizeof(fallback_line),
                    "custom_place_branch=fallback_default_plane_done;%d(%s)",
                    custom_plane_status,
                    CodexErrorLabel(custom_plane_status));
                CodexAppendDebugFile(fallback_line);
            }
        }
        CodexAppendDebugFile("stage=after_custom_place_plane_test");
        if (custom_plane_status == PRO_TK_NO_ERROR)
            CodexAppendText(summary, sizeof(summary), "; custom place plane created");
        else
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "custom place plane", custom_plane_status, NULL, custom_plane_debug);
    }
    else if (CodexActionHasValue(actions.test_custom_plane_orient))
    {
        CodexAppendDebugFile("stage=before_custom_orient_plane_test");
        custom_plane_status = CodexCreateDatumPlaneFromNamedReference(
            solid,
            L"TOP",
            10.0,
            L"CDEX_SKETCH_ORIENT",
            custom_plane_debug,
            sizeof(custom_plane_debug));
        CodexAppendDebugFile("stage=after_custom_orient_plane_test");
        if (custom_plane_status == PRO_TK_NO_ERROR)
            CodexAppendText(summary, sizeof(summary), "; custom orient plane created");
        else
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "custom orient plane", custom_plane_status, NULL, custom_plane_debug);
    }
    else if (CodexActionHasValue(actions.test_custom_plane_aux))
    {
        CodexAppendDebugFile("stage=before_custom_aux_plane_test");
        custom_plane_status = CodexCreateDatumPlaneFromNamedReference(
            solid,
            L"RIGHT",
            15.0,
            L"CDEX_SKETCH_AUX",
            custom_plane_debug,
            sizeof(custom_plane_debug));
        CodexAppendDebugFile("stage=after_custom_aux_plane_test");
        if (custom_plane_status == PRO_TK_NO_ERROR)
            CodexAppendText(summary, sizeof(summary), "; custom aux plane created");
        else
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "custom aux plane", custom_plane_status, NULL, custom_plane_debug);
    }
    else if (CodexActionHasValue(actions.phone_length) &&
        CodexActionHasValue(actions.phone_width) &&
        CodexActionHasValue(actions.phone_thickness))
    {
        double camera_length = CodexActionHasValue(actions.phone_camera_length) ? CodexActionToDouble(actions.phone_camera_length) : 24.0;
        double camera_width = CodexActionHasValue(actions.phone_camera_width) ? CodexActionToDouble(actions.phone_camera_width) : 12.0;
        double camera_height = CodexActionHasValue(actions.phone_camera_height) ? CodexActionToDouble(actions.phone_camera_height) : 2.0;

        CodexAppendDebugFile("stage=before_phone_body_creation");
        phone_status = CodexCreateRectangleSketchCurve(
            solid,
            CodexActionToDouble(actions.phone_length),
            CodexActionToDouble(actions.phone_width),
            CodexActionToDouble(actions.phone_thickness),
            &phone_errors,
            phone_debug,
            sizeof(phone_debug));
        CodexAppendDebugFile("stage=after_phone_body_creation");
        if (phone_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, sizeof(summary), "; phone body created");
            CodexAppendDebugFile("stage=before_phone_camera_island_creation");
            phone_status = CodexCreatePhoneCameraIslandFeature(
                solid,
                CodexActionToDouble(actions.phone_length),
                CodexActionToDouble(actions.phone_width),
                camera_length,
                camera_width,
                camera_height,
                &phone_errors,
                phone_debug,
                sizeof(phone_debug));
            CodexAppendDebugFile("stage=after_phone_camera_island_creation");
            if (phone_status == PRO_TK_NO_ERROR)
            {
                CodexAppendText(summary, sizeof(summary), "; camera island created");
                if (CodexActionHasValue(actions.slot_length) && CodexActionHasValue(actions.slot_width))
                {
                    CodexAppendDebugFile("stage=before_slot_cut_creation");
                    slot_status = CodexCreateCenteredSlotCut(
                        solid,
                        CodexActionToDouble(actions.slot_length),
                        CodexActionToDouble(actions.slot_width),
                        &slot_errors,
                        slot_debug,
                        sizeof(slot_debug));
                    CodexAppendDebugFile("stage=after_slot_cut_creation");
                    if (slot_status == PRO_TK_NO_ERROR)
                    {
                        CodexAppendText(summary, sizeof(summary), "; slot cut created");
                    }
                    else
                    {
                        CodexAppendFeatureFailureSummary(summary, sizeof(summary), "slot cut", slot_status, &slot_errors, slot_debug);
                    }
                }
                if (CodexActionHasValue(actions.round_radius))
                {
                    CodexAppendDebugFile("stage=before_round_creation");
                    round_status = CodexCreatePrimaryRoundEdges(
                        solid,
                        CodexActionToDouble(actions.round_radius),
                        &round_errors,
                        round_debug,
                        sizeof(round_debug));
                    CodexAppendDebugFile("stage=after_round_creation");
                    if (round_status == PRO_TK_NO_ERROR)
                    {
                        CodexAppendText(summary, sizeof(summary), "; round created");
                    }
                    else
                    {
                        CodexAppendFeatureFailureSummary(summary, sizeof(summary), "round", round_status, &round_errors, round_debug);
                    }
                }
            }
            else
            {
                CodexAppendFeatureFailureSummary(summary, sizeof(summary), "camera island", phone_status, &phone_errors, phone_debug);
            }
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "phone body", phone_status, &phone_errors, phone_debug);
        }
    }
    else if (CodexActionHasValue(actions.hex_size))
    {
        CodexAppendDebugFile("stage=before_hex_prism_creation");
        block_status = CodexCreateHexPrismFeature(
            solid,
            CodexActionToDouble(actions.hex_size),
            CodexActionHasValue(actions.hex_height) ? CodexActionToDouble(actions.hex_height) : 20.0,
            &block_errors,
            block_debug,
            sizeof(block_debug));
        CodexAppendDebugFile("stage=after_hex_prism_creation");
        if (block_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, sizeof(summary), "; hex prism feature created");
            if (CodexActionHasValue(actions.round_radius))
            {
                CodexAppendDebugFile("stage=before_round_creation");
                round_status = CodexCreatePrimaryRoundEdges(
                    solid,
                    CodexActionToDouble(actions.round_radius),
                    &round_errors,
                    round_debug,
                    sizeof(round_debug));
                CodexAppendDebugFile("stage=after_round_creation");
                if (round_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; round created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "round", round_status, &round_errors, round_debug);
                }
            }
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "hex prism", block_status, &block_errors, block_debug);
        }
    }
    else if (CodexActionHasValue(actions.l_length) &&
        CodexActionHasValue(actions.l_width) &&
        CodexActionHasValue(actions.l_height))
    {
        CodexAppendDebugFile("stage=before_l_prism_creation");
        block_status = CodexCreateLPrismFeature(
            solid,
            CodexActionToDouble(actions.l_length),
            CodexActionToDouble(actions.l_width),
            CodexActionToDouble(actions.l_height),
            &block_errors,
            block_debug,
            sizeof(block_debug));
        CodexAppendDebugFile("stage=after_l_prism_creation");
        if (block_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, sizeof(summary), "; l prism feature created");
            if (CodexActionHasValue(actions.round_radius))
            {
                CodexAppendDebugFile("stage=before_round_creation");
                round_status = CodexCreatePrimaryRoundEdges(
                    solid,
                    CodexActionToDouble(actions.round_radius),
                    &round_errors,
                    round_debug,
                    sizeof(round_debug));
                CodexAppendDebugFile("stage=after_round_creation");
                if (round_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; round created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "round", round_status, &round_errors, round_debug);
                }
            }
            if (CodexActionHasValue(actions.round2_radius))
            {
                CodexAppendDebugFile("stage=before_round_secondary_creation");
                round_status = CodexCreatePrimaryRoundEdges(
                    solid,
                    CodexActionToDouble(actions.round2_radius),
                    &round_errors,
                    round_debug,
                    sizeof(round_debug));
                CodexAppendDebugFile("stage=after_round_secondary_creation");
                if (round_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; secondary round created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "secondary round", round_status, &round_errors, round_debug);
                }
            }
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "l prism", block_status, &block_errors, block_debug);
        }
    }
    else if (CodexActionHasValue(actions.bracket_length) &&
        CodexActionHasValue(actions.bracket_width) &&
        CodexActionHasValue(actions.bracket_height))
    {
        int ribs = CodexActionToInt(actions.bracket_ribs);
        CodexAppendDebugFile("stage=before_bracket_creation");
        block_status = CodexCreateBracketFeature(
            solid,
            CodexActionToDouble(actions.bracket_length),
            CodexActionToDouble(actions.bracket_width),
            CodexActionToDouble(actions.bracket_height),
            &block_errors,
            block_debug,
            sizeof(block_debug));
        CodexAppendDebugFile("stage=after_bracket_creation");
        if (block_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, sizeof(summary), "; bracket feature created");
            rib_status = CodexRunBracketFollowupFeature(
                solid,
                &actions,
                &rib_errors,
                rib_debug,
                sizeof(rib_debug));
            CodexAppendBracketFollowupSummary(
                summary,
                sizeof(summary),
                ribs,
                rib_status,
                &rib_errors,
                rib_debug);
            if (CodexActionHasValue(actions.hole_diameter))
            {
                CodexAppendDebugFile("stage=before_through_hole_creation");
                hole_status = CodexCreateCenteredThroughHole(
                    solid,
                    CodexActionToDouble(actions.hole_diameter),
                    &hole_errors,
                    hole_debug,
                    sizeof(hole_debug));
                CodexAppendDebugFile("stage=after_through_hole_creation");
                if (hole_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; through hole created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "through hole", hole_status, &hole_errors, hole_debug);
                }
            }
            if (CodexActionHasValue(actions.slot_length) && CodexActionHasValue(actions.slot_width))
            {
                CodexAppendDebugFile("stage=before_slot_cut_creation");
                slot_status = CodexCreateCenteredSlotCut(
                    solid,
                    CodexActionToDouble(actions.slot_length),
                    CodexActionToDouble(actions.slot_width),
                    &slot_errors,
                    slot_debug,
                    sizeof(slot_debug));
                CodexAppendDebugFile("stage=after_slot_cut_creation");
                if (slot_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; slot cut created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "slot cut", slot_status, &slot_errors, slot_debug);
                }
            }
            if (CodexActionHasValue(actions.slot2_length) && CodexActionHasValue(actions.slot2_width))
            {
                CodexAppendDebugFile("stage=before_slot_cut_secondary_creation");
                slot_status = CodexCreateCenteredSlotCut(
                    solid,
                    CodexActionToDouble(actions.slot2_length),
                    CodexActionToDouble(actions.slot2_width),
                    &slot_errors,
                    slot_debug,
                    sizeof(slot_debug));
                CodexAppendDebugFile("stage=after_slot_cut_secondary_creation");
                if (slot_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; secondary slot cut created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "secondary slot cut", slot_status, &slot_errors, slot_debug);
                }
            }
            if (CodexActionHasValue(actions.round_radius))
            {
                CodexAppendDebugFile("stage=before_round_creation");
                round_status = CodexCreatePrimaryRoundEdges(
                    solid,
                    CodexActionToDouble(actions.round_radius),
                    &round_errors,
                    round_debug,
                    sizeof(round_debug));
                CodexAppendDebugFile("stage=after_round_creation");
                if (round_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; round created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "round", round_status, &round_errors, round_debug);
                }
            }
            if (CodexActionHasValue(actions.round2_radius))
            {
                CodexAppendDebugFile("stage=before_round_secondary_creation");
                round_status = CodexCreatePrimaryRoundEdges(
                    solid,
                    CodexActionToDouble(actions.round2_radius),
                    &round_errors,
                    round_debug,
                    sizeof(round_debug));
                CodexAppendDebugFile("stage=after_round_secondary_creation");
                if (round_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; secondary round created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "secondary round", round_status, &round_errors, round_debug);
                }
            }
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "bracket feature", block_status, &block_errors, block_debug);
        }
    }
    else if (CodexActionHasValue(actions.cylinder_diameter))
    {
        CodexAppendDebugFile("stage=before_cylinder_creation");
        block_status = CodexCreateCylinderFeature(
            solid,
            CodexActionToDouble(actions.cylinder_diameter),
            CodexActionToDouble(actions.cylinder_height),
            &block_errors,
            block_debug,
            sizeof(block_debug));
        CodexAppendDebugFile("stage=after_cylinder_creation");
        if (block_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, sizeof(summary), "; cylinder feature created");
            if (CodexActionHasValue(actions.hole_diameter))
            {
                CodexAppendDebugFile("stage=before_through_hole_creation");
                hole_status = CodexCreateCenteredThroughHole(
                    solid,
                    CodexActionToDouble(actions.hole_diameter),
                    &hole_errors,
                    hole_debug,
                    sizeof(hole_debug));
                CodexAppendDebugFile("stage=after_through_hole_creation");
                if (hole_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; through hole created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "through hole", hole_status, &hole_errors, hole_debug);
                }
            }
            if (CodexActionHasValue(actions.slot_length) && CodexActionHasValue(actions.slot_width))
            {
                CodexAppendDebugFile("stage=before_slot_cut_creation");
                slot_status = CodexCreateCenteredSlotCut(
                    solid,
                    CodexActionToDouble(actions.slot_length),
                    CodexActionToDouble(actions.slot_width),
                    &slot_errors,
                    slot_debug,
                    sizeof(slot_debug));
                CodexAppendDebugFile("stage=after_slot_cut_creation");
                if (slot_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; slot cut created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "slot cut", slot_status, &slot_errors, slot_debug);
                }
            }
            if (CodexActionHasValue(actions.round_radius))
            {
                CodexAppendDebugFile("stage=before_round_creation");
                round_status = CodexCreatePrimaryRoundEdges(
                    solid,
                    CodexActionToDouble(actions.round_radius),
                    &round_errors,
                    round_debug,
                    sizeof(round_debug));
                CodexAppendDebugFile("stage=after_round_creation");
                if (round_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; round created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "round", round_status, &round_errors, round_debug);
                }
            }
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "cylinder feature", block_status, &block_errors, block_debug);
        }
    }
    else if (CodexActionHasValue(actions.block_length) &&
             CodexActionHasValue(actions.block_width) &&
             CodexActionHasValue(actions.block_height))
    {
        CodexAppendDebugFile("stage=before_sketch_creation");
        block_status = CodexCreateRectangleSketchCurve(
            solid,
            CodexActionToDouble(actions.block_length),
            CodexActionToDouble(actions.block_width),
            CodexActionToDouble(actions.block_height),
            &block_errors,
            block_debug,
            sizeof(block_debug));
        CodexAppendDebugFile("stage=after_sketch_creation");
        if (block_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, sizeof(summary), "; block feature created");
            if (CodexActionHasValue(actions.hole_diameter))
            {
                CodexAppendDebugFile("stage=before_through_hole_creation");
                hole_status = CodexCreateCenteredThroughHole(
                    solid,
                    CodexActionToDouble(actions.hole_diameter),
                    &hole_errors,
                    hole_debug,
                    sizeof(hole_debug));
                CodexAppendDebugFile("stage=after_through_hole_creation");
                if (hole_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; through hole created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "through hole", hole_status, &hole_errors, hole_debug);
                }
            }
            if (CodexActionHasValue(actions.slot_length) && CodexActionHasValue(actions.slot_width))
            {
                CodexAppendDebugFile("stage=before_slot_cut_creation");
                slot_status = CodexCreateCenteredSlotCut(
                    solid,
                    CodexActionToDouble(actions.slot_length),
                    CodexActionToDouble(actions.slot_width),
                    &slot_errors,
                    slot_debug,
                    sizeof(slot_debug));
                CodexAppendDebugFile("stage=after_slot_cut_creation");
                if (slot_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; slot cut created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "slot cut", slot_status, &slot_errors, slot_debug);
                }
            }
            if (CodexActionHasValue(actions.round_radius))
            {
                CodexAppendDebugFile("stage=before_round_creation");
                round_status = CodexCreatePrimaryRoundEdges(
                    solid,
                    CodexActionToDouble(actions.round_radius),
                    &round_errors,
                    round_debug,
                    sizeof(round_debug));
                CodexAppendDebugFile("stage=after_round_creation");
                if (round_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; round created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "round", round_status, &round_errors, round_debug);
                }
            }
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "block feature", block_status, &block_errors, block_debug);
        }
    }
    else if (CodexActionHasValue(actions.equation_curve_radius) ||
             CodexActionHasValue(actions.equation_curve_length) ||
             CodexActionHasValue(actions.equation_curve_pitch))
    {
        ProError curve_status = PRO_TK_NO_ERROR;
        ProErrorlist curve_errors;
        char curve_debug[768] = "";
        double radius_value = CodexActionHasValue(actions.equation_curve_radius) ? CodexActionToDouble(actions.equation_curve_radius) : 0.7;
        double length_value = CodexActionHasValue(actions.equation_curve_length) ? CodexActionToDouble(actions.equation_curve_length) : 5.1;
        double pitch_value = CodexActionHasValue(actions.equation_curve_pitch) ? CodexActionToDouble(actions.equation_curve_pitch) : 0.3;
        double param_min_value = CodexActionHasValue(actions.equation_curve_param_min) ? CodexActionToDouble(actions.equation_curve_param_min) : 0.0;
        double param_max_value = CodexActionHasValue(actions.equation_curve_param_max) ? CodexActionToDouble(actions.equation_curve_param_max) : 1.0;
        const char *axis = CodexActionHasValue(actions.equation_curve_axis) ? actions.equation_curve_axis : "y";
        const char *handedness = CodexActionHasValue(actions.equation_curve_handedness) ? actions.equation_curve_handedness : "right";
        double start_phase_deg = CodexActionHasValue(actions.equation_curve_start_phase) ? CodexActionToDouble(actions.equation_curve_start_phase) : 0.0;

        memset(&curve_errors, 0, sizeof(curve_errors));
        CodexAppendDebugFile("stage=before_equation_curve_create");
        curve_status = CodexCreateHelixEquationCurve(
            solid,
            actions.equation_curve_name,
            actions.equation_curve_csys,
            radius_value,
            length_value,
            pitch_value,
            param_min_value,
            param_max_value,
            axis,
            handedness,
            start_phase_deg,
            &curve_errors,
            curve_debug,
            sizeof(curve_debug));
        CodexAppendDebugFile("stage=after_equation_curve_create");
        if (curve_status == PRO_TK_NO_ERROR)
        {
            char fragment[320];
            snprintf(
                fragment,
                sizeof(fragment),
                "; equation curve created name=%s csys=%s R=%.3f L=%.3f p=%.3f",
                CodexActionHasValue(actions.equation_curve_name) ? actions.equation_curve_name : "CODEX_EQ_CURVE",
                CodexActionHasValue(actions.equation_curve_csys) ? actions.equation_curve_csys : "CS0",
                radius_value,
                length_value,
                pitch_value);
            CodexAppendText(summary, sizeof(summary), fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "equation curve", curve_status, &curve_errors, curve_debug);
        }
    }
    else if (CodexActionHasValue(actions.hole_diameter))
    {
        CodexAppendDebugFile("stage=before_through_hole_creation");
        hole_status = CodexCreateCenteredThroughHole(
            solid,
            CodexActionToDouble(actions.hole_diameter),
            &hole_errors,
            hole_debug,
            sizeof(hole_debug));
        CodexAppendDebugFile("stage=after_through_hole_creation");
        if (hole_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, sizeof(summary), "; through hole created");
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "through hole", hole_status, &hole_errors, hole_debug);
        }
    }
    else if (CodexActionHasValue(actions.slot_length) && CodexActionHasValue(actions.slot_width))
    {
        CodexAppendDebugFile("stage=before_slot_cut_creation");
        slot_status = CodexCreateCenteredSlotCut(
            solid,
            CodexActionToDouble(actions.slot_length),
            CodexActionToDouble(actions.slot_width),
            &slot_errors,
            slot_debug,
            sizeof(slot_debug));
        CodexAppendDebugFile("stage=after_slot_cut_creation");
        if (slot_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, sizeof(summary), "; slot cut created");
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "slot cut", slot_status, &slot_errors, slot_debug);
        }
    }
    else if (CodexActionHasValue(actions.round_radius))
    {
        CodexAppendDebugFile("stage=before_round_creation");
        round_status = CodexCreatePrimaryRoundEdges(
            solid,
            CodexActionToDouble(actions.round_radius),
            &round_errors,
            round_debug,
            sizeof(round_debug));
        CodexAppendDebugFile("stage=after_round_creation");
        if (round_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, sizeof(summary), "; round created");
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "round", round_status, &round_errors, round_debug);
        }
    }
    else
    {
        if (!CodexActionHasValue(actions.analyze_current_solid))
        {
            CodexAppendText(summary, sizeof(summary), "; no create_phone, create_bracket, create_block, create_cylinder, analyze_current_solid or create_through_hole action");
            CodexAppendDebugFile("stage=skip_feature_creation_no_supported_action");
        }
    }

    if (CodexActionHasValue(actions.cut_reference))
    {
        const char *cut_profile = CodexActionHasValue(actions.cut_profile) ? actions.cut_profile : "rectangle";
        const char *place_ref_src = actions.cut_reference;
        const char *orient_ref_src = CodexActionHasValue(actions.cut_orient_reference) ? actions.cut_orient_reference : "TOP";
        double place_offset = CodexActionHasValue(actions.cut_offset) ? CodexActionToDouble(actions.cut_offset) : 6.0;
        double orient_offset = CodexActionHasValue(actions.cut_orient_offset) ? CodexActionToDouble(actions.cut_orient_offset) : 10.0;
        double length = CodexActionHasValue(actions.cut_length) ? CodexActionToDouble(actions.cut_length) : 40.0;
        double width = CodexActionHasValue(actions.cut_width) ? CodexActionToDouble(actions.cut_width) : 20.0;
        double height = CodexActionHasValue(actions.cut_height) ? CodexActionToDouble(actions.cut_height) : 10.0;
        int cut_std_direction;
        int cut_material_side;
        wchar_t place_ref_w[64];
        wchar_t orient_ref_w[64];
        char cut_place_log[512] = "";
        char cut_log[768] = "";
        ProErrorlist cut_errors;

        memset(place_ref_w, 0, sizeof(place_ref_w));
        memset(orient_ref_w, 0, sizeof(orient_ref_w));
        memset(&cut_errors, 0, sizeof(cut_errors));
        followup_cut_debug[0] = '\0';
        CodexChooseDefaultCutSide(place_ref_src, place_offset, &cut_std_direction, &cut_material_side);
        cut_std_direction = CodexParseCutDirectionValue(actions.cut_direction, cut_std_direction);
        cut_material_side = CodexParseCutMaterialSideValue(actions.cut_material_side, cut_material_side);

        CodexAppendDebugFile("stage=before_plane_plus_extrude_cut_create");
        if (_stricmp(cut_profile, "rectangle") != 0 && _stricmp(cut_profile, "profile_json") != 0)
        {
            custom_plane_status = PRO_TK_UNSUPPORTED;
            snprintf(cut_log, sizeof(cut_log), "; unsupported cut profile=%s; current packaged interface supports rectangle/profile_json only", cut_profile);
        }
        else if (MultiByteToWideChar(CP_UTF8, 0, place_ref_src, -1, place_ref_w, (int)(sizeof(place_ref_w) / sizeof(place_ref_w[0]))) <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
            CodexAppendDebugFile("plane_plus_cut_place_reference_utf8_to_wide_failed");
        }
        else if (MultiByteToWideChar(CP_UTF8, 0, orient_ref_src, -1, orient_ref_w, (int)(sizeof(orient_ref_w) / sizeof(orient_ref_w[0]))) <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
            CodexAppendDebugFile("plane_plus_cut_orient_reference_utf8_to_wide_failed");
        }
        else
        {
            custom_plane_status = CodexCreateDatumPlaneFromNamedReference(
                solid,
                place_ref_w,
                place_offset,
                L"CDEX_CUT_PLACE",
                cut_place_log,
                sizeof(cut_place_log));
            if (custom_plane_status == PRO_TK_NO_ERROR)
            {
                if (_stricmp(cut_profile, "profile_json") == 0)
                {
                    CodexClearLoadedProfileJson();
                    custom_plane_status = CodexLoadProfileJsonFromFile(
                        actions.cut_profile_json_file,
                        cut_log,
                        sizeof(cut_log));
                    if (custom_plane_status == PRO_TK_NO_ERROR)
                    {
                        custom_plane_status = CodexCreateProfileJsonSketchCutOnNamedPlanes(
                            solid,
                            height,
                            L"CDEX_CUT_PLACE",
                            place_ref_w,
                            orient_ref_w,
                            cut_std_direction,
                            cut_material_side,
                            &cut_errors,
                            cut_log,
                            sizeof(cut_log));
                    }
                    CodexClearLoadedProfileJson();
                }
                else
                {
                    custom_plane_status = CodexCreateRectangleSketchCutOnNamedPlanes(
                        solid,
                        length,
                        width,
                        height,
                        L"CDEX_CUT_PLACE",
                        place_ref_w,
                        orient_ref_w,
                        cut_std_direction,
                        cut_material_side,
                        &cut_errors,
                        cut_log,
                        sizeof(cut_log));
                }
            }
        }
        CodexAppendDebugFile("stage=after_plane_plus_extrude_cut_create");
        if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            char fragment[256];
            snprintf(
                fragment,
                sizeof(fragment),
                "; plane+extrude-cut succeeded profile=%s ref=%s place=%.3f orient_ref=%s orient_offset=%.3f size=%.3fx%.3fx%.3f",
                cut_profile,
                place_ref_src,
                place_offset,
                orient_ref_src,
                orient_offset,
                length,
                width,
                height);
            CodexAppendText(summary, sizeof(summary), fragment);
        }
        else
        {
            snprintf(
                followup_cut_debug,
                sizeof(followup_cut_debug),
                "%s",
                cut_log[0] != '\0' ? cut_log : cut_place_log);
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "plane plus extrude cut", custom_plane_status, &cut_errors, followup_cut_debug);
        }
    }

    CodexAppendDebugFile("stage=model_save_begin");
    save_status = ProMdlSave(current_model);
    {
        char save_line[96];
        snprintf(
            save_line,
            sizeof(save_line),
            "stage=model_save_done; status=%d(%s)",
            save_status,
            CodexErrorLabel(save_status));
        CodexAppendDebugFile(save_line);
    }
    if (save_status == PRO_TK_NO_ERROR)
    {
        CodexAppendText(summary, sizeof(summary), "; model saved");
    }
    else
    {
        char fragment[64];
        snprintf(fragment, sizeof(fragment), "; save failed(%d)", save_status);
        CodexAppendText(summary, sizeof(summary), fragment);
    }

    if (CodexActionHasValue(actions.test_custom_planes) ||
        CodexActionHasValue(actions.test_custom_plane_place) ||
        CodexActionHasValue(actions.test_custom_plane_orient) ||
        CodexActionHasValue(actions.test_custom_plane_aux))
    {
        snprintf(
            debug_report,
            sizeof(debug_report),
            "part=%s\nsummary=%s\nfeature=custom_planes_test\ncustom_plane_debug=%s\n",
            active_part_name,
            summary,
            custom_plane_debug[0] != '\0' ? custom_plane_debug : "(empty)");
        swprintf(
            message,
            PRO_LINE_SIZE,
            L"%S: %S. Full log: last_run_debug.txt",
            active_part_name,
            summary);
    }
    else if (CodexActionHasValue(actions.phone_length) &&
        CodexActionHasValue(actions.phone_width) &&
        CodexActionHasValue(actions.phone_thickness))
    {
        snprintf(
            debug_report,
            sizeof(debug_report),
            "part=%s\nsummary=%s\nfeature=phone\nlength=%s\nwidth=%s\nthickness=%s\ncamera_length=%s\ncamera_width=%s\ncamera_height=%s\nbody_debug=%s\ncamera_debug=%s\n",
            active_part_name,
            summary,
            actions.phone_length,
            actions.phone_width,
            actions.phone_thickness,
            CodexActionHasValue(actions.phone_camera_length) ? actions.phone_camera_length : "24",
            CodexActionHasValue(actions.phone_camera_width) ? actions.phone_camera_width : "12",
            CodexActionHasValue(actions.phone_camera_height) ? actions.phone_camera_height : "2",
            phone_debug[0] != '\0' ? phone_debug : "(empty)",
            phone_debug[0] != '\0' ? phone_debug : "(empty)");
        swprintf(
            message,
            PRO_LINE_SIZE,
            L"%S: %S. Full log: last_run_debug.txt",
            active_part_name,
            summary);
    }
    else if (CodexActionHasValue(actions.bracket_length) &&
        CodexActionHasValue(actions.bracket_width) &&
        CodexActionHasValue(actions.bracket_height))
    {
        snprintf(
            debug_report,
            sizeof(debug_report),
            "part=%s\nsummary=%s\nfeature=bracket\nlength=%s\nwidth=%s\nheight=%s\nribs=%s\nfeature_debug=%s\nrib_debug=%s\nhole_debug=%s\n",
            active_part_name,
            summary,
            actions.bracket_length,
            actions.bracket_width,
            actions.bracket_height,
            CodexActionHasValue(actions.bracket_ribs) ? actions.bracket_ribs : "0",
            block_debug[0] != '\0' ? block_debug : "(empty)",
            rib_debug[0] != '\0' ? rib_debug : "(empty)",
            hole_debug[0] != '\0' ? hole_debug : "(empty)");
        swprintf(
            message,
            PRO_LINE_SIZE,
            L"%S: %S. Full log: last_run_debug.txt",
            active_part_name,
            summary);
    }
    else if (CodexActionHasValue(actions.cylinder_diameter))
    {
        snprintf(
            debug_report,
            sizeof(debug_report),
            "part=%s\nsummary=%s\nfeature=cylinder\ndiameter=%s\nheight=%s\nfeature_debug=%s\nhole_debug=%s\n",
            active_part_name,
            summary,
            actions.cylinder_diameter,
            CodexActionHasValue(actions.cylinder_height) ? actions.cylinder_height : "(default:120)",
            block_debug[0] != '\0' ? block_debug : "(empty)",
            hole_debug[0] != '\0' ? hole_debug : "(empty)");
        swprintf(
            message,
            PRO_LINE_SIZE,
            L"%S: %S. Full log: last_run_debug.txt",
            active_part_name,
            summary);
    }
    else if (CodexActionHasValue(actions.block_length) &&
             CodexActionHasValue(actions.block_width) &&
             CodexActionHasValue(actions.block_height))
    {
        snprintf(
            debug_report,
            sizeof(debug_report),
            "part=%s\nsummary=%s\nfeature=block\nsketch_size=%sx%s\nfeature_height=%s\nfeature_debug=%s\nhole_debug=%s\n",
            active_part_name,
            summary,
            actions.block_length,
            actions.block_width,
            actions.block_height,
            block_debug[0] != '\0' ? block_debug : "(empty)",
            hole_debug[0] != '\0' ? hole_debug : "(empty)");
        swprintf(
            message,
            PRO_LINE_SIZE,
            L"%S: %S. Full log: last_run_debug.txt",
            active_part_name,
            summary);
    }
    else
    {
        snprintf(
            debug_report,
            sizeof(debug_report),
            "part=%s\nsummary=%s\nblock_debug=%s\nhole_debug=%s\n",
            active_part_name,
            summary,
            block_debug[0] != '\0' ? block_debug : "(empty)",
            hole_debug[0] != '\0' ? hole_debug : "(empty)");
        swprintf(message, PRO_LINE_SIZE, L"%S: %S. Full log: last_run_debug.txt", active_part_name, summary);
    }

    CodexAppendDebugFile("----summary----");
    CodexAppendDebugFile(debug_report);
    CodexAppendDebugFile("stage=execute_pending_job_return");
    if (custom_place_plane_sel != NULL) ProSelectionFree(&custom_place_plane_sel);
    if (custom_orient_plane_sel != NULL) ProSelectionFree(&custom_orient_plane_sel);
    if (custom_aux_plane_sel != NULL) ProSelectionFree(&custom_aux_plane_sel);
    if (preflight_seed_place != NULL) ProSelectionFree(&preflight_seed_place);
    if (preflight_seed_orient != NULL) ProSelectionFree(&preflight_seed_orient);
    if (preflight_seed_aux != NULL) ProSelectionFree(&preflight_seed_aux);
    CodexShowMessage(message);
    return 0;
}

static void CodexRegisterMenu(void)
{
    ProError status;
    ProFileName msg_file = L"codex_msgs.txt";
    uiCmdCmdId show_model_cmd_id;
    uiCmdCmdId read_job_cmd_id;
    uiCmdCmdId execute_job_cmd_id;
    uiCmdCmdId launch_prompt_cmd_id;
    uiCmdCmdId launch_server_cmd_id;

    status = ProCmdActionAdd(
        "CodexShowModel",
        (uiCmdCmdActFn)CodexShowModelCommand,
        uiProe2ndImmediate,
        CodexAccessDefault,
        PRO_B_TRUE,
        PRO_B_TRUE,
        &show_model_cmd_id);

    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_FOUND)
    {
        CodexShowMessage(L"Failed to register Codex command.");
        return;
    }

    status = ProCmdActionAdd(
        "CodexReadPendingJob",
        (uiCmdCmdActFn)CodexReadPendingJobCommand,
        uiProe2ndImmediate,
        CodexAccessDefault,
        PRO_B_TRUE,
        PRO_B_TRUE,
        &read_job_cmd_id);

    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_FOUND)
    {
        CodexShowMessage(L"Failed to register Copilot job command.");
        return;
    }

    status = ProCmdActionAdd(
        "CodexExecutePendingJob",
        (uiCmdCmdActFn)CodexExecutePendingJobCommand,
        uiProe2ndImmediate,
        CodexAccessDefault,
        PRO_B_TRUE,
        PRO_B_TRUE,
        &execute_job_cmd_id);

    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_FOUND)
    {
        CodexShowMessage(L"Failed to register Copilot execute command.");
        return;
    }

    status = ProCmdActionAdd(
        "CodexLaunchPromptScript",
        (uiCmdCmdActFn)CodexLaunchPromptScriptCommand,
        uiProe2ndImmediate,
        CodexAccessDefault,
        PRO_B_TRUE,
        PRO_B_TRUE,
        &launch_prompt_cmd_id);

    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_FOUND)
    {
        CodexShowMessage(L"Failed to register prompt launcher command.");
        return;
    }

    status = ProCmdActionAdd(
        "CodexLaunchServerScript",
        (uiCmdCmdActFn)CodexLaunchServerScriptCommand,
        uiProe2ndImmediate,
        CodexAccessDefault,
        PRO_B_TRUE,
        PRO_B_TRUE,
        &launch_server_cmd_id);

    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_FOUND)
    {
        CodexShowMessage(L"Failed to register server launcher command.");
        return;
    }

    status = ProMenubarMenuAdd(
        "CodexMenu",
        "Codex Menu Label",
        "Help",
        PRO_B_TRUE,
        L"codex_msgs.txt");

    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_FOUND)
    {
        CodexShowMessage(L"Failed to add Codex menu.");
        return;
    }

    status = ProMenubarmenuPushbuttonAdd(
        "CodexMenu",
        "CodexShowModelBtn",
        "Codex Show Model Label",
        "Codex Show Model Help",
        NULL,
        PRO_B_TRUE,
        show_model_cmd_id,
        msg_file);

    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_FOUND)
    {
        CodexShowMessage(L"Failed to add Codex button.");
    }

    status = ProMenubarmenuPushbuttonAdd(
        "CodexMenu",
        "CodexReadPendingJobBtn",
        "Codex Read Pending Job Label",
        "Codex Read Pending Job Help",
        "CodexShowModelBtn",
        PRO_B_TRUE,
        read_job_cmd_id,
        msg_file);

    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_FOUND)
    {
        CodexShowMessage(L"Failed to add Copilot job button.");
    }

    status = ProMenubarmenuPushbuttonAdd(
        "CodexMenu",
        "CodexExecutePendingJobBtn",
        "Codex Execute Pending Job Label",
        "Codex Execute Pending Job Help",
        "CodexReadPendingJobBtn",
        PRO_B_TRUE,
        execute_job_cmd_id,
        msg_file);

    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_FOUND)
    {
        CodexShowMessage(L"Failed to add Copilot execute button.");
    }

    status = ProMenubarmenuPushbuttonAdd(
        "CodexMenu",
        "CodexLaunchPromptScriptBtn",
        "Codex Launch Prompt Script Label",
        "Codex Launch Prompt Script Help",
        "CodexExecutePendingJobBtn",
        PRO_B_TRUE,
        launch_prompt_cmd_id,
        msg_file);

    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_FOUND)
    {
        CodexShowMessage(L"Failed to add prompt launcher button.");
    }

    status = ProMenubarmenuPushbuttonAdd(
        "CodexMenu",
        "CodexLaunchServerScriptBtn",
        "Codex Launch Server Script Label",
        "Codex Launch Server Script Help",
        "CodexLaunchPromptScriptBtn",
        PRO_B_TRUE,
        launch_server_cmd_id,
        msg_file);

    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_FOUND)
    {
        CodexShowMessage(L"Failed to add server launcher button.");
    }
}

int user_initialize(void)
{
    CodexShowMessage(L"Codex Toolkit Bridge loaded.");
    CodexRegisterMenu();

    return PRO_TK_NO_ERROR;
}

void user_terminate(void)
{
    CodexShowMessage(L"Codex Toolkit Bridge unloaded.");
}
