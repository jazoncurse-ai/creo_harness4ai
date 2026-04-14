static ProError CodexPopulateSweepProfileCircle(
    ProSection section,
    double radius,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProWSecerror sec_errors = NULL;
    Pro2dCircledef circle;
    int entity_id;
    ProBoolean intent_manager_is_used = PRO_B_FALSE;
    char line_log[256];

    memset(&circle, 0, sizeof(circle));
    circle.type = PRO_2D_CIRCLE;
    circle.center[0] = 0.0;
    circle.center[1] = 0.0;
    circle.radius = radius;

    status = ProSectionIntentManagerModeGet(section, &intent_manager_is_used);
    if (status == PRO_TK_NO_ERROR && intent_manager_is_used == PRO_B_TRUE)
    {
        ProSectionIntentManagerModeSet(section, PRO_B_FALSE);
    }

    status = ProSectionEntityAdd(section, (Pro2dEntdef *)&circle, &entity_id);
    snprintf(line_log, sizeof(line_log), "sweep_profile_circle_add=%d;id=%d;radius=%.4f",
             (int)status, entity_id, radius);
    CodexAppendDebugFile(line_log);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendText(debug_log, debug_log_size, line_log);
        return status;
    }

    status = ProSectionEpsilonSet(section, 0.1);

    if (status == PRO_TK_NO_ERROR)
    {
        status = ProSecerrorAlloc(&sec_errors);
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProSectionAutodim(section, &sec_errors);
            snprintf(line_log, sizeof(line_log), "sweep_profile_circle_autodim=%d", (int)status);
            CodexAppendDebugFile(line_log);
            ProSecerrorFree(&sec_errors);
        }
    }

    if (status == PRO_TK_NO_ERROR)
    {
        status = ProSecerrorAlloc(&sec_errors);
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProSectionRegenerate(section, &sec_errors);
            snprintf(line_log, sizeof(line_log), "sweep_profile_circle_regenerate=%d", (int)status);
            CodexAppendDebugFile(line_log);
            ProSecerrorFree(&sec_errors);
        }
    }

    return status;
}

static ProError CodexPopulateSweepProfileTriangle(
    ProSection section,
    double size,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProWSecerror sec_errors = NULL;
    Pro2dLinedef line;
    int entity_id;
    ProBoolean intent_manager_is_used = PRO_B_FALSE;
    char line_log[256];
    double tri[3][4];
    int i;
    int sentinel_id = -1;

    (void)size;
    /* Equilateral triangle, side ~= 0.29, centered at origin */
    tri[0][0] = -0.145000; tri[0][1] = -0.083716; tri[0][2] =  0.145000; tri[0][3] = -0.083716;
    tri[1][0] =  0.145000; tri[1][1] = -0.083716; tri[1][2] =  0.000000; tri[1][3] =  0.167432;
    tri[2][0] =  0.000000; tri[2][1] =  0.167432; tri[2][2] = -0.145000; tri[2][3] = -0.083716;

    (void)debug_log_size;

    status = ProSectionIntentManagerModeGet(section, &intent_manager_is_used);
    snprintf(line_log, sizeof(line_log), "eq_sweep_section_im_get_before=%d;value=%d", (int)status, (int)intent_manager_is_used);
    CodexAppendDebugFile(line_log);
    if (status == PRO_TK_NO_ERROR)
    {
        ProError im_set_status = ProSectionIntentManagerModeSet(section, PRO_B_FALSE);
        snprintf(line_log, sizeof(line_log), "eq_sweep_section_im_set_off=%d", (int)im_set_status);
        CodexAppendDebugFile(line_log);
        if (im_set_status == PRO_TK_NO_ERROR)
        {
            status = ProSectionIntentManagerModeGet(section, &intent_manager_is_used);
            snprintf(line_log, sizeof(line_log), "eq_sweep_section_im_get_after=%d;value=%d", (int)status, (int)intent_manager_is_used);
            CodexAppendDebugFile(line_log);
        }
    }

    memset(&line, 0, sizeof(line));
    line.type = PRO_2D_LINE;
    CodexAppendDebugFile("sweep_section_write_geom_begin");

    CodexAppendDebugFile("sentinel_line_add_begin");
    line.end1[0] = 0.0;
    line.end1[1] = 0.0;
    line.end2[0] = 10.0;
    line.end2[1] = 0.0;
    status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &sentinel_id);
    snprintf(line_log, sizeof(line_log), "sentinel_line_add_end=%d;line_id=%d", (int)status, sentinel_id);
    CodexAppendDebugFile(line_log);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendText(debug_log, debug_log_size, line_log);
        return status;
    }
    status = ProSectionEntityDelete(section, sentinel_id);
    snprintf(line_log, sizeof(line_log), "sentinel_line_delete=%d;line_id=%d", (int)status, sentinel_id);
    CodexAppendDebugFile(line_log);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendText(debug_log, debug_log_size, line_log);
        return status;
    }

    for (i = 0; i < 3; ++i)
    {
        snprintf(line_log, sizeof(line_log), "tri_line_%d_add_begin=(%.6f,%.6f)->(%.6f,%.6f)",
                 i + 1, tri[i][0], tri[i][1], tri[i][2], tri[i][3]);
        CodexAppendDebugFile(line_log);
        line.end1[0] = tri[i][0];
        line.end1[1] = tri[i][1];
        line.end2[0] = tri[i][2];
        line.end2[1] = tri[i][3];
        status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
        snprintf(line_log, sizeof(line_log), "tri_line_%d_add_end=%d;id=%d",
                 i + 1, (int)status, entity_id);
        CodexAppendDebugFile(line_log);
        if (status != PRO_TK_NO_ERROR)
        {
            CodexAppendText(debug_log, debug_log_size, line_log);
            return status;
        }
    }

    CodexAppendDebugFile("sweep_section_autodim_begin");
    status = ProSecerrorAlloc(&sec_errors);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProSectionAutodim(section, &sec_errors);
        snprintf(line_log, sizeof(line_log), "section_autodim=%d", (int)status);
        CodexAppendDebugFile(line_log);
        ProSecerrorFree(&sec_errors);
        sec_errors = NULL;
    }

    CodexAppendDebugFile("sweep_section_solve_begin");
    if (status == PRO_TK_NO_ERROR)
    {
        ProSectionShape shape = PRO_SECSHAPE_EMPTY;
        status = ProSecerrorAlloc(&sec_errors);
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProSectionRegenerate(section, &sec_errors);
            snprintf(line_log, sizeof(line_log), "section_regen=%d", (int)status);
            CodexAppendDebugFile(line_log);
            ProSecerrorFree(&sec_errors);
            sec_errors = NULL;
        }
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProSectionShapeGet(section, &shape);
            snprintf(line_log, sizeof(line_log), "section_shape=%d;shape=%d", (int)status, (int)shape);
            CodexAppendDebugFile(line_log);
        }
    }
    CodexAppendDebugFile("sweep_section_solve_end");
    return status;
}

static ProError CodexProbeSectionSingleLine(
    ProSection section,
    const char *prefix,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    Pro2dLinedef line;
    int line_id = -1;
    char line_log[256];

    memset(&line, 0, sizeof(line));
    line.type = PRO_2D_LINE;
    line.end1[0] = 0.0;
    line.end1[1] = 0.0;
    line.end2[0] = 10.0;
    line.end2[1] = 0.0;

    snprintf(line_log, sizeof(line_log), "%s_line_add_begin", prefix);
    CodexAppendDebugFile(line_log);
    status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &line_id);
    snprintf(line_log, sizeof(line_log), "%s_line_add=%d;line_id=%d", prefix, (int)status, line_id);
    CodexAppendDebugFile(line_log);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendText(debug_log, debug_log_size, line_log);
        return status;
    }

    status = ProSectionEntityDelete(section, line_id);
    snprintf(line_log, sizeof(line_log), "%s_line_delete=%d;line_id=%d", prefix, (int)status, line_id);
    CodexAppendDebugFile(line_log);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendText(debug_log, debug_log_size, line_log);
    }
    return status;
}

