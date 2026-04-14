/* Auto-extracted feature operations implementation module. */

static int g_codex_last_helical_axis_feature_id = -1;
static int g_codex_last_helical_path_feature_id = -1;
static int g_codex_last_helical_profile_feature_id = -1;
static int g_codex_last_equation_curve_feature_id = -1;
static Pro3dPnt g_codex_last_equation_curve_start_point = {0.0, 0.0, 0.0};
static int g_codex_last_equation_curve_start_point_valid = 0;

static void CodexFormatFixed4Text(double value, char *buffer, size_t buffer_size)
{
    long long scaled = 0;
    long long whole = 0;
    long long frac = 0;
    int negative = 0;

    if (buffer == NULL || buffer_size == 0)
    {
        return;
    }

    scaled = (long long)((value >= 0.0 ? value : -value) * 10000.0 + 0.5);
    whole = scaled / 10000;
    frac = scaled % 10000;
    negative = (value < 0.0) ? 1 : 0;

    if (negative)
    {
        _snprintf_s(buffer, buffer_size, _TRUNCATE, "-%lld.%04lld", whole, frac);
    }
    else
    {
        _snprintf_s(buffer, buffer_size, _TRUNCATE, "%lld.%04lld", whole, frac);
    }
}

static ProError CodexWriteEquationCurveXmlTemplate(
    ProSolid solid,
    ProSelection csys_sel,
    const wchar_t *feature_name,
    int csys_type,
    double param_min,
    double param_max,
    const char *equation_utf8,
    ProPath xml_path_out,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status = PRO_TK_NO_ERROR;
    ProModelitem csys_item;
    ProName model_name_w;
    char model_name[PRO_NAME_SIZE] = "";
    char feature_name_text[PRO_NAME_SIZE] = "";
    char xml_path_utf8[PRO_PATH_SIZE] = "D:\\PTC\\CodexToolkitBridge\\queue\\equation_curve_runtime.xml";
    FILE *xml_file = NULL;

    if (solid == NULL || csys_sel == NULL || feature_name == NULL || equation_utf8 == NULL || xml_path_out == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    memset(&csys_item, 0, sizeof(csys_item));
    memset(model_name_w, 0, sizeof(model_name_w));

    status = ProSelectionModelitemGet(csys_sel, &csys_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProMdlNameGet((ProMdl)solid, model_name_w);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    ProWstringToString(model_name, model_name_w);
    ProWstringToString(feature_name_text, (wchar_t *)feature_name);

    xml_file = fopen(xml_path_utf8, "wb");
    if (xml_file == NULL)
    {
        return PRO_TK_CANT_OPEN;
    }

    fprintf(xml_file,
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n\n"
        "<PRO_E_FEATURE_TREE  AppName=\"Pro/ENGINEER\" AppVersion=\"10.0\"\n"
        "\t xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\"\n"
        "\t xsi:noNamespaceSchemaLocation=\"ProTKFeature.xsd\" type=\"compound\">\n"
        "  <PRO_E_FEATURE_TYPE type=\"int\">PRO_FEAT_CURVE</PRO_E_FEATURE_TYPE>\n"
        "  <PRO_E_CURVE_TYPE type=\"int\">27</PRO_E_CURVE_TYPE>\n"
        "  <PRO_E_STD_FEATURE_NAME type=\"wstring\">%s</PRO_E_STD_FEATURE_NAME>\n"
        "  <PRO_E_CRV_FR_EQ_REF_CSYS type=\"selection\">\n"
        "    <PRO_XML_REFERENCE type=\"reference\">\n"
        "      <PRO_XML_REFERENCE_OWNER type=\"owner\">%s.prt</PRO_XML_REFERENCE_OWNER>\n"
        "      <PRO_XML_REFERENCE_ID type=\"id\">%d</PRO_XML_REFERENCE_ID>\n"
        "      <PRO_XML_REFERENCE_TYPE type=\"protype\">PRO_CSYS</PRO_XML_REFERENCE_TYPE>\n"
        "    </PRO_XML_REFERENCE>\n"
        "  </PRO_E_CRV_FR_EQ_REF_CSYS>\n"
        "  <PRO_E_CRV_FR_EQ_CSYS_TYPE type=\"int\">%d</PRO_E_CRV_FR_EQ_CSYS_TYPE>\n"
        "  <PRO_E_CRV_FR_EQ_PARAM_MIN type=\"double\">%.6f</PRO_E_CRV_FR_EQ_PARAM_MIN>\n"
        "  <PRO_E_CRV_FR_EQ_PARAM_MAX type=\"double\">%.6f</PRO_E_CRV_FR_EQ_PARAM_MAX>\n"
        "  <PRO_E_CRV_ENTER_EQUATION type=\"wstring\">%s</PRO_E_CRV_ENTER_EQUATION>\n"
        "</PRO_E_FEATURE_TREE>\n",
        feature_name_text,
        model_name,
        csys_item.id,
        csys_type,
        param_min,
        param_max,
        equation_utf8);

    fclose(xml_file);
    xml_file = NULL;

    ProStringToWstring(xml_path_out, xml_path_utf8);
    if (debug_log != NULL && debug_log_size > 0)
    {
        _snprintf_s(debug_log, debug_log_size, _TRUNCATE, "; equation_curve_xml_owner=%s.prt; equation_curve_xml_csys_id=%d",
            model_name, csys_item.id);
    }
    return PRO_TK_NO_ERROR;
}

static ProError CodexCreateEquationCurveFeature(
    ProSolid solid,
    const char *feature_name_utf8,
    const char *csys_name_utf8,
    int csys_type,
    double param_min,
    double param_max,
    const char *equation_utf8,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status = PRO_TK_NO_ERROR;
    ProErrorlist errors;
    ProFeature feature;
    ProModelitem model_item;
    ProSelection model_sel = NULL;
    ProSelection csys_sel = NULL;
    ProElement root = NULL;
    ProElement elem = NULL;
    ProElement xml_root = NULL;
    wchar_t feature_name[PRO_NAME_SIZE];
    wchar_t csys_name[PRO_NAME_SIZE];
    wchar_t equation_w[1024];
    wchar_t debug_tree_path[512];
    wchar_t xml_tree_path[PRO_PATH_SIZE];
    char stage_log[2048] = "";
    char xml_log[256] = "";
    ProXMLErrorlist *xml_errors = NULL;

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&model_item, 0, sizeof(model_item));
    if (out_errors != NULL) memset(out_errors, 0, sizeof(*out_errors));

    ProStringToWstring(feature_name, CodexActionHasValue(feature_name_utf8) ? feature_name_utf8 : "CODEX_EQ_CURVE");
    ProStringToWstring(csys_name, CodexActionHasValue(csys_name_utf8) ? csys_name_utf8 : "PRT_CSYS_DEF");
    ProStringToWstring(equation_w, equation_utf8 != NULL ? equation_utf8 : "");

    CodexAppendDebugFile("mode=create_equation_curve_feature");

    if (equation_utf8 == NULL || equation_utf8[0] == '\0')
    {
        status = PRO_TK_BAD_INPUTS;
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "equation_curve_missing_equation", status);
        goto cleanup;
    }

    status = CodexFindCsysSelectionFromFeatureId(solid, 4, &csys_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "equation_curve_find_origin_feature4_csys", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindNamedCsysSelection(solid, csys_name, &csys_sel);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "equation_curve_find_csys", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CURVE, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_CURVE_TYPE, PRO_CURVE_TYPE_FROM_EQUATION, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_FEATURE_NAME, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementWstringSet(elem, feature_name);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementSelection(PRO_E_CRV_FR_EQ_REF_CSYS, csys_sel, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_CRV_FR_EQ_CSYS_TYPE, csys_type, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementDouble(PRO_E_CRV_FR_EQ_PARAM_MIN, param_min, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementDouble(PRO_E_CRV_FR_EQ_PARAM_MAX, param_max, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_CRV_ENTER_EQUATION, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementWstringSet(elem, equation_w);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "equation_curve_build_tree", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    ProStringToWstring(debug_tree_path, L"D:/PTC/CodexToolkitBridge/queue/equation_curve_attempt_tree.xml");
    status = ProElemtreeWrite(root, PRO_ELEMTREE_XML, debug_tree_path);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "equation_curve_write_attempt_tree", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR) status = ProFeatureCreate(model_sel, root, NULL, 0, &feature, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "equation_curve_create_feature", status);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendFeatureErrors(stage_log, sizeof(stage_log), &errors);
    }
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexWriteEquationCurveXmlTemplate(
            solid,
            csys_sel,
            feature_name,
            csys_type,
            param_min,
            param_max,
            equation_utf8,
            xml_tree_path,
            xml_log,
            sizeof(xml_log));
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "equation_curve_write_xml_template", status);
        CodexAppendText(stage_log, sizeof(stage_log), xml_log);
        CodexCheckpointDebug(stage_log);
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProElemtreeFromXMLCreate(xml_tree_path, &xml_root, &xml_errors);
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "equation_curve_xml_read_tree", status);
            if (status != PRO_TK_NO_ERROR && xml_errors != NULL)
            {
                char xml_error_line[256];
                _snprintf_s(xml_error_line, sizeof(xml_error_line), _TRUNCATE,
                    "; xml_error_line=%d; xml_error_col=%d",
                    xml_errors[0].line_number,
                    xml_errors[0].column_number);
                CodexAppendText(stage_log, sizeof(stage_log), xml_error_line);
            }
            CodexCheckpointDebug(stage_log);
        }
        if (status == PRO_TK_NO_ERROR)
        {
            memset(&errors, 0, sizeof(errors));
            status = ProFeatureCreate(model_sel, xml_root, NULL, 0, &feature, &errors);
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "equation_curve_create_feature_from_xml", status);
            if (status != PRO_TK_NO_ERROR)
            {
                CodexAppendFeatureErrors(stage_log, sizeof(stage_log), &errors);
            }
            CodexCheckpointDebug(stage_log);
            if (status == PRO_TK_NO_ERROR)
            {
                root = NULL;
            }
        }
    }
    if (status == PRO_TK_NO_ERROR)
    {
        double radius_value = 0.0;
        double length_value = 0.0;
        double pitch_value = 0.0;
        double angle_deg = 0.0;
        double angle_rad = 0.0;

        g_codex_last_equation_curve_feature_id = feature.id;
        g_codex_last_equation_curve_start_point_valid = 0;
        if (equation_utf8 != NULL)
        {
            if (sscanf(equation_utf8, "x=%lf*cos((%lf/%lf)*t*360)", &radius_value, &length_value, &pitch_value) == 3 &&
                pitch_value != 0.0)
            {
                angle_deg = (length_value / pitch_value) * param_min * 360.0;
                angle_rad = angle_deg * 3.14159265358979323846 / 180.0;
                g_codex_last_equation_curve_start_point[0] = radius_value * cos(angle_rad);
                g_codex_last_equation_curve_start_point[1] = radius_value * sin(angle_rad);
                g_codex_last_equation_curve_start_point[2] = length_value * param_min;
                g_codex_last_equation_curve_start_point_valid = 1;
            }
        }
        CodexAppendText(stage_log, sizeof(stage_log), "; equation_curve_feature_created");
        CodexCheckpointDebug(stage_log);
    }

cleanup:
    CodexAppendDebugFile("equation_curve_cleanup_begin");
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", stage_log[0] != '\0' ? stage_log : "; no debug generated");
    }
    if (xml_errors != NULL)
    {
        CodexAppendDebugFile("equation_curve_cleanup_xml_errors_begin");
        ProXmlerrorlistProarrayFree(&xml_errors);
        CodexAppendDebugFile("equation_curve_cleanup_xml_errors_done");
    }
    if (xml_root != NULL)
    {
        CodexAppendDebugFile("equation_curve_cleanup_xml_root_begin");
        ProElementFree(&xml_root);
        CodexAppendDebugFile("equation_curve_cleanup_xml_root_done");
    }
    if (root != NULL)
    {
        CodexAppendDebugFile("equation_curve_cleanup_root_begin");
        ProElementFree(&root);
        CodexAppendDebugFile("equation_curve_cleanup_root_done");
    }
    if (csys_sel != NULL)
    {
        CodexAppendDebugFile("equation_curve_cleanup_csys_sel_begin");
        ProSelectionFree(&csys_sel);
        CodexAppendDebugFile("equation_curve_cleanup_csys_sel_done");
    }
    if (model_sel != NULL)
    {
        CodexAppendDebugFile("equation_curve_cleanup_model_sel_begin");
        ProSelectionFree(&model_sel);
        CodexAppendDebugFile("equation_curve_cleanup_model_sel_done");
    }
    CodexAppendDebugFile("equation_curve_cleanup_end");
    return status;
}

static ProError CodexCreateHelixEquationCurve(
    ProSolid solid,
    const char *feature_name_utf8,
    const char *csys_name_utf8,
    double radius,
    double length_value,
    double pitch,
    double param_min,
    double param_max,
    const char *axis,            /* "x", "y", "z" */
    const char *handedness,      /* "right", "left" */
    double start_phase_deg,      /* 起始相位角(度) */
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    char radius_text[64];
    char length_text[64];
    char pitch_text[64];
    char phase_text[64];
    char sign_text[16];
    char equation_buffer[512];
    const char *equation = equation_buffer;
    char equation_debug[1200];
    double phase = start_phase_deg * 3.14159265358979323846 / 180.0;
    double sign = (handedness != NULL && strcmp(handedness, "left") == 0) ? -1.0 : 1.0;
    const char *use_axis = (axis != NULL && axis[0] != '\0') ? axis : "y";

    CodexFormatFixed4Text(radius, radius_text, sizeof(radius_text));
    CodexFormatFixed4Text(length_value, length_text, sizeof(length_text));
    CodexFormatFixed4Text(pitch, pitch_text, sizeof(pitch_text));
    CodexFormatFixed4Text(phase, phase_text, sizeof(phase_text));
    snprintf(sign_text, sizeof(sign_text), "%f", sign);

    if (strcmp(use_axis, "y") == 0)
    {
        /* 绕Y轴: x=R*cos((2*pi*L/p)*t+phase), y=L*t, z=sign*R*sin((2*pi*L/p)*t+phase) */
        _snprintf_s(
            equation_buffer,
            sizeof(equation_buffer),
            _TRUNCATE,
            "x=%s*cos((%s/%s)*t*360+%s)\n"
            "y=%s*t\n"
            "z=%s*%s*sin((%s/%s)*t*360+%s)",
            radius_text, length_text, pitch_text, phase_text,
            length_text,
            sign_text, radius_text, length_text, pitch_text, phase_text);
    }
    else if (strcmp(use_axis, "x") == 0)
    {
        /* 绕X轴: x=L*t, y=R*cos((2*pi*L/p)*t+phase), z=sign*R*sin((2*pi*L/p)*t+phase) */
        _snprintf_s(
            equation_buffer,
            sizeof(equation_buffer),
            _TRUNCATE,
            "x=%s*t\n"
            "y=%s*cos((%s/%s)*t*360+%s)\n"
            "z=%s*%s*sin((%s/%s)*t*360+%s)",
            length_text,
            radius_text, length_text, pitch_text, phase_text,
            sign_text, radius_text, length_text, pitch_text, phase_text);
    }
    else
    {
        /* 绕Z轴: x=R*cos((2*pi*L/p)*t+phase), y=sign*R*sin((2*pi*L/p)*t+phase), z=L*t */
        _snprintf_s(
            equation_buffer,
            sizeof(equation_buffer),
            _TRUNCATE,
            "x=%s*cos((%s/%s)*t*360+%s)\n"
            "y=%s*%s*sin((%s/%s)*t*360+%s)\n"
            "z=%s*t",
            radius_text, length_text, pitch_text, phase_text,
            sign_text, radius_text, length_text, pitch_text, phase_text,
            length_text);
    }

    snprintf(equation_debug, sizeof(equation_debug), "equation_curve_text=%s", equation);
    CodexAppendDebugFile(equation_debug);
    CodexAppendDebugFile("equation_curve_csys_type=cartesian");

    return CodexCreateEquationCurveFeature(
        solid,
        feature_name_utf8,
        csys_name_utf8,
        PRO_CRV_FR_EQ_CSYS_TYPE_CARTESIAN,
        param_min,
        param_max,
        equation,
        out_errors,
        debug_log,
        debug_log_size);
}

static ProError CodexAddEmptySketchSelectSkeleton(ProElement parent_section)
{
    ProError status = PRO_TK_NO_ERROR;
    ProElement elem = NULL;
    ProElement sec_select = NULL;
    ProElement curve_collection = NULL;
    ProElement surf_chain_cmpnd = NULL;
    ProElement surf_chain_method = NULL;
    ProElement surf_chain_ref_surfs = NULL;
    ProElement surf_chain_surf = NULL;
    ProElement surf_chain_ref = NULL;
    ProElement bln_verts = NULL;
    ProElement sec_use_sketch = NULL;

    if (parent_section == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    status = ProElementAlloc(PRO_E_SEC_USE_SKETCH, &sec_use_sketch);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(parent_section, NULL, sec_use_sketch);

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_SELECT, &sec_select);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(parent_section, NULL, sec_select);

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_CURVE_COLLECTION_APPL, &curve_collection);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sec_select, NULL, curve_collection);

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SURF_CHAIN_CMPND, &surf_chain_cmpnd);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sec_select, NULL, surf_chain_cmpnd);

    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_SURF_CHAIN_METHOD, 0, &surf_chain_method);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(surf_chain_cmpnd, NULL, surf_chain_method);

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SURF_CHAIN_REF_SURFS, &surf_chain_ref_surfs);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(surf_chain_cmpnd, NULL, surf_chain_ref_surfs);

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SURF_CHAIN_SURF, &surf_chain_surf);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(surf_chain_ref_surfs, NULL, surf_chain_surf);

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SURF_CHAIN_REF, &surf_chain_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(surf_chain_surf, NULL, surf_chain_ref);

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_BLN_VERTS, &bln_verts);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sec_select, NULL, bln_verts);

    if (status != PRO_TK_NO_ERROR)
    {
        if (sec_use_sketch != NULL) ProElementFree(&sec_use_sketch);
        if (bln_verts != NULL) ProElementFree(&bln_verts);
        if (surf_chain_ref != NULL) ProElementFree(&surf_chain_ref);
        if (surf_chain_surf != NULL) ProElementFree(&surf_chain_surf);
        if (surf_chain_ref_surfs != NULL) ProElementFree(&surf_chain_ref_surfs);
        if (surf_chain_method != NULL) ProElementFree(&surf_chain_method);
        if (surf_chain_cmpnd != NULL) ProElementFree(&surf_chain_cmpnd);
        if (curve_collection != NULL) ProElementFree(&curve_collection);
        if (sec_select != NULL) ProElementFree(&sec_select);
    }

    return status;
}

static void CodexComputeBracketSecondaryProfile(
    double length,
    double width,
    double height,
    double *rect_length,
    double *rect_width,
    double *depth_value)
{
    double local_rect_length = 20.0;
    double local_rect_width = 12.0;
    double local_depth = 8.0;

    if (height > 0.0)
    {
        local_depth = height / 3.0;
        if (local_depth < 4.0)
        {
            local_depth = 4.0;
        }
    }
    if (length > 0.0)
    {
        local_rect_length = length / 5.0;
        if (local_rect_length < 10.0)
        {
            local_rect_length = 10.0;
        }
    }
    if (width > 0.0)
    {
        local_rect_width = width / 5.0;
        if (local_rect_width < 6.0)
        {
            local_rect_width = 6.0;
        }
    }

    if (rect_length != NULL) *rect_length = local_rect_length;
    if (rect_width != NULL) *rect_width = local_rect_width;
    if (depth_value != NULL) *depth_value = local_depth;
}

static void CodexComputePhoneCameraIslandProfile(
    double phone_length,
    double phone_width,
    double camera_length,
    double camera_width,
    double camera_height,
    double *origin_x,
    double *origin_y,
    double *rect_length,
    double *rect_width,
    double *depth_value)
{
    double local_phone_length = phone_length > 0.0 ? phone_length : 152.0;
    double local_phone_width = phone_width > 0.0 ? phone_width : 72.0;
    double local_rect_length = camera_length > 0.0 ? camera_length : 24.0;
    double local_rect_width = camera_width > 0.0 ? camera_width : 18.0;
    double local_depth = camera_height > 0.0 ? camera_height : 2.0;
    double inset_x = 8.0;
    double inset_y = 8.0;

    if (local_rect_length > local_phone_length / 2.5)
    {
        local_rect_length = local_phone_length / 2.5;
    }
    if (local_rect_width > local_phone_width / 2.5)
    {
        local_rect_width = local_phone_width / 2.5;
    }
    if (local_depth < 1.0)
    {
        local_depth = 1.0;
    }

    if (origin_x != NULL) *origin_x = (-local_phone_length / 2.0) + inset_x;
    if (origin_y != NULL) *origin_y = (local_phone_width / 2.0) - local_rect_width - inset_y;
    if (rect_length != NULL) *rect_length = local_rect_length;
    if (rect_width != NULL) *rect_width = local_rect_width;
    if (depth_value != NULL) *depth_value = local_depth;
}

static ProError CodexFeatureToSelection(
    ProFeature *feature,
    ProSelection *selection)
{
    ProError status;

    if (feature == NULL || selection == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *selection = NULL;
    status = ProFeatureSelectionGet(feature, selection);
    if (status == PRO_TK_NO_ERROR)
    {
        return status;
    }

    return ProSelectionAlloc(NULL, (ProModelitem *)feature, selection);
}

static ProError CodexCreateExternalSketchProtrusion(
    ProSolid solid,
    ProFeature *sketch_feature,
    double depth_value,
    int std_direction_value,
    int material_side_value,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection sketch_feature_sel = NULL;
    ProReference external_sketch_ref = NULL;
    ProModelitem model_item;
    ProFeature protrusion_feature;
    ProFeatureCreateOptions *opts = NULL;
    ProElement root = NULL;
    ProElement e_feature_type = NULL;
    ProElement e_feature_form = NULL;
    ProElement e_solid_type = NULL;
    ProElement e_remove_material = NULL;
    ProElement e_feat_form_is_thin = NULL;
    ProElement e_std_matrlside = NULL;
    ProElement e_std_direction = NULL;
    ProElement e_std_ext_depth = NULL;
    ProElement e_ext_depth_from = NULL;
    ProElement e_ext_depth_from_type = NULL;
    ProElement e_ext_depth_to = NULL;
    ProElement e_ext_depth_to_type = NULL;
    ProElement e_ext_depth_to_value = NULL;
    ProElement e_std_section = NULL;
    ProElement e_sec_use_sketch = NULL;
    char last_step[192] = "";

    memset(&errors, 0, sizeof(errors));
    memset(&protrusion_feature, 0, sizeof(protrusion_feature));
    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }

    CodexAppendDebugFile("mode=official_external_sketch_protrusion");

    status = CodexFeatureToSelection(sketch_feature, &sketch_feature_sel);
    CodexDebugStepStatusLine("second_extsketch_feature_selection", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(sketch_feature_sel, &external_sketch_ref);
    CodexDebugStepStatusLine("second_extsketch_feature_reference", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    CodexDebugStepStatusLine("second_extsketch_prepare_model_sel", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    CodexDebugStepStatusLine("second_extsketch_alloc_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TYPE, &e_feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_feature_type, PRO_FEAT_PROTRUSION);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_type);
    CodexDebugStepStatusLine("second_extsketch_set_feature_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_FORM, &e_feature_form);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_feature_form, PRO_EXTRUDE);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_form);
    CodexDebugStepStatusLine("second_extsketch_set_feature_form", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_EXT_SURF_CUT_SOLID_TYPE, &e_solid_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_solid_type, PRO_EXT_FEAT_TYPE_SOLID);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_solid_type);
    CodexDebugStepStatusLine("second_extsketch_set_solid_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_REMOVE_MATERIAL, &e_remove_material);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_remove_material, PRO_EXT_MATERIAL_ADD);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_remove_material);
    CodexDebugStepStatusLine("second_extsketch_set_remove_material", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEAT_FORM_IS_THIN, &e_feat_form_is_thin);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_feat_form_is_thin, PRO_EXT_FEAT_FORM_NO_THIN);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feat_form_is_thin);
    CodexDebugStepStatusLine("second_extsketch_set_thin_form", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_EXT_DEPTH, &e_std_ext_depth);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_ext_depth);
    CodexDebugStepStatusLine("second_extsketch_add_depth_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM, &e_ext_depth_from);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_ext_depth, NULL, e_ext_depth_from);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM_TYPE, &e_ext_depth_from_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_ext_depth_from_type, PRO_EXT_DEPTH_FROM_NONE);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_from, NULL, e_ext_depth_from_type);
    CodexDebugStepStatusLine("second_extsketch_set_depth_from", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_EXT_DEPTH_TO, &e_ext_depth_to);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_ext_depth, NULL, e_ext_depth_to);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_TO_TYPE, &e_ext_depth_to_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_ext_depth_to_type, PRO_EXT_DEPTH_TO_BLIND);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_to, NULL, e_ext_depth_to_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_TO_VALUE, &e_ext_depth_to_value);
    if (status == PRO_TK_NO_ERROR) status = ProElementDoubleSet(e_ext_depth_to_value, depth_value);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_to, NULL, e_ext_depth_to_value);
    CodexDebugStepStatusLine("second_extsketch_set_depth_to", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_SECTION, &e_std_section);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_section);
    CodexDebugStepStatusLine("second_extsketch_add_std_section", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_SEC_USE_SKETCH, &e_sec_use_sketch);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(e_sec_use_sketch, external_sketch_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_section, NULL, e_sec_use_sketch);
    CodexDebugStepStatusLine("second_extsketch_link_external_sketch", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_DIRECTION, &e_std_direction);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_std_direction, std_direction_value);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_direction);
    CodexDebugStepStatusLine("second_extsketch_set_std_direction", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_MATRLSIDE, &e_std_matrlside);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_std_matrlside, material_side_value);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_matrlside);
    CodexDebugStepStatusLine("second_extsketch_set_std_matrlside", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
    CodexDebugStepStatusLine("second_extsketch_prepare_opts", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &protrusion_feature, &errors);
    CodexDebugStepStatusLine("second_extsketch_create_attempt", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("second_extsketch_feature_created=1");
    }

cleanup:
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", last_step[0] != '\0' ? last_step : "; no debug generated");
    }
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (root != NULL) ProElementFree(&root);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    if (sketch_feature_sel != NULL) ProSelectionFree(&sketch_feature_sel);
    return status;
}

static ProError CodexCreateExternalSketchCut(
    ProSolid solid,
    ProFeature *sketch_feature,
    double depth_value,
    int std_direction_value,
    int material_side_value,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection sketch_feature_sel = NULL;
    ProReference external_sketch_ref = NULL;
    ProModelitem model_item;
    ProFeature cut_feature;
    ProFeatureCreateOptions *opts = NULL;
    ProElement root = NULL;
    ProElement e_feature_type = NULL;
    ProElement e_feature_form = NULL;
    ProElement e_solid_type = NULL;
    ProElement e_remove_material = NULL;
    ProElement e_feat_form_is_thin = NULL;
    ProElement e_std_ext_depth = NULL;
    ProElement e_ext_depth_from = NULL;
    ProElement e_ext_depth_from_type = NULL;
    ProElement e_ext_depth_to = NULL;
    ProElement e_ext_depth_to_type = NULL;
    ProElement e_ext_depth_to_value = NULL;
    ProElement e_std_matrlside = NULL;
    ProElement e_std_direction = NULL;
    ProElement e_std_section = NULL;
    ProElement e_sec_use_sketch = NULL;
    char last_step[192] = "";

    memset(&errors, 0, sizeof(errors));
    memset(&cut_feature, 0, sizeof(cut_feature));
    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }

    CodexAppendDebugFile("mode=official_external_sketch_cut");

    status = CodexFeatureToSelection(sketch_feature, &sketch_feature_sel);
    CodexDebugStepStatusLine("slot_extsketch_feature_selection", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(sketch_feature_sel, &external_sketch_ref);
    CodexDebugStepStatusLine("slot_extsketch_feature_reference", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    CodexDebugStepStatusLine("slot_extsketch_prepare_model_sel", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    CodexDebugStepStatusLine("slot_extsketch_alloc_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TYPE, &e_feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_feature_type, PRO_FEAT_PROTRUSION);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_type);
    CodexDebugStepStatusLine("slot_extsketch_set_feature_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_FORM, &e_feature_form);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_feature_form, PRO_EXTRUDE);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_form);
    CodexDebugStepStatusLine("slot_extsketch_set_feature_form", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_EXT_SURF_CUT_SOLID_TYPE, &e_solid_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_solid_type, PRO_EXT_FEAT_TYPE_SOLID);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_solid_type);
    CodexDebugStepStatusLine("slot_extsketch_set_solid_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_REMOVE_MATERIAL, &e_remove_material);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_remove_material, PRO_EXT_MATERIAL_REMOVE);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_remove_material);
    CodexDebugStepStatusLine("slot_extsketch_set_remove_material", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEAT_FORM_IS_THIN, &e_feat_form_is_thin);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_feat_form_is_thin, PRO_EXT_FEAT_FORM_NO_THIN);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feat_form_is_thin);
    CodexDebugStepStatusLine("slot_extsketch_set_thin_form", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_EXT_DEPTH, &e_std_ext_depth);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_ext_depth);
    CodexDebugStepStatusLine("slot_extsketch_add_depth_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM, &e_ext_depth_from);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_ext_depth, NULL, e_ext_depth_from);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM_TYPE, &e_ext_depth_from_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_ext_depth_from_type, PRO_EXT_DEPTH_FROM_NONE);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_from, NULL, e_ext_depth_from_type);
    CodexDebugStepStatusLine("slot_extsketch_set_depth_from", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_EXT_DEPTH_TO, &e_ext_depth_to);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_ext_depth, NULL, e_ext_depth_to);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_TO_TYPE, &e_ext_depth_to_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_ext_depth_to_type, PRO_EXT_DEPTH_TO_BLIND);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_to, NULL, e_ext_depth_to_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_TO_VALUE, &e_ext_depth_to_value);
    if (status == PRO_TK_NO_ERROR) status = ProElementDoubleSet(e_ext_depth_to_value, depth_value);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_to, NULL, e_ext_depth_to_value);
    CodexDebugStepStatusLine("slot_extsketch_set_depth_to", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_SECTION, &e_std_section);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_section);
    CodexDebugStepStatusLine("slot_extsketch_add_std_section", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_SEC_USE_SKETCH, &e_sec_use_sketch);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(e_sec_use_sketch, external_sketch_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_section, NULL, e_sec_use_sketch);
    CodexDebugStepStatusLine("slot_extsketch_link_external_sketch", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_DIRECTION, &e_std_direction);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_std_direction, std_direction_value);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_direction);
    CodexDebugStepStatusLine("slot_extsketch_set_std_direction", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_MATRLSIDE, &e_std_matrlside);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_std_matrlside, material_side_value);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_matrlside);
    CodexDebugStepStatusLine("slot_extsketch_set_std_matrlside", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
    CodexDebugStepStatusLine("slot_extsketch_prepare_opts", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &cut_feature, &errors);
    CodexDebugStepStatusLine("slot_extsketch_create_attempt", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("slot_extsketch_feature_created=1");
    }

cleanup:
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", last_step[0] != '\0' ? last_step : "; no debug generated");
    }
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (root != NULL) ProElementFree(&root);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    if (sketch_feature_sel != NULL) ProSelectionFree(&sketch_feature_sel);
    return status;
}

static ProError CodexCreateCenteredThroughHole(
    ProSolid solid,
    double diameter,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection prim_sel = NULL;
    ProSelection ref1_sel = NULL;
    ProSelection ref2_sel = NULL;
    ProReference prim_ref = NULL;
    ProReference ref1 = NULL;
    ProReference ref2 = NULL;
    ProModelitem model_item;
    ProFeature created_feature;
    ProFeatureCreateOptions *opts = NULL;
    ProElement feat_tree = NULL;
    ProElement elem_feattype = NULL;
    ProElement elem_featform = NULL;
    ProElement elem_hle_com = NULL;
    ProElement elem_hle_type_new = NULL;
    ProElement elem_diameter = NULL;
    ProElement elem_hole_std_depth = NULL;
    ProElement elem_hole_depth_to = NULL;
    ProElement elem_hole_depth_to_type = NULL;
    ProElement elem_hole_depth_from = NULL;
    ProElement elem_hole_depth_from_type = NULL;
    ProElement elem_hle_placement = NULL;
    ProElement elem_hle_prim_ref = NULL;
    ProElement elem_hle_pl_type = NULL;
    ProElement elem_hle_dim_ref1 = NULL;
    ProElement elem_hle_dim_dist1 = NULL;
    ProElement elem_hle_dim_ref2 = NULL;
    ProElement elem_hle_dim_dist2 = NULL;
    char last_step[192] = "";

    memset(&errors, 0, sizeof(errors));
    memset(&created_feature, 0, sizeof(created_feature));
    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }

    CodexAppendDebugFile("mode=official_centered_through_hole");

    status = CodexFindNamedSurfaceSelection(solid, L"TOP", &prim_sel);
    CodexDebugStepStatusLine("through_hole_find_prim_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFindNamedSurfaceSelection(solid, L"RIGHT", &ref1_sel);
    CodexDebugStepStatusLine("through_hole_find_dim_ref1", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFindNamedSurfaceSelection(solid, L"FRONT", &ref2_sel);
    CodexDebugStepStatusLine("through_hole_find_dim_ref2", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(prim_sel, &prim_ref);
    CodexDebugStepStatusLine("through_hole_prim_to_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(ref1_sel, &ref1);
    CodexDebugStepStatusLine("through_hole_dim1_to_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(ref2_sel, &ref2);
    CodexDebugStepStatusLine("through_hole_dim2_to_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &feat_tree);
    CodexDebugStepStatusLine("through_hole_alloc_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TYPE, &elem_feattype);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(elem_feattype, PRO_FEAT_HOLE);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(feat_tree, NULL, elem_feattype);
    CodexDebugStepStatusLine("through_hole_set_feature_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_FORM, &elem_featform);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(elem_featform, PRO_HLE_TYPE_STRAIGHT);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(feat_tree, NULL, elem_featform);
    CodexDebugStepStatusLine("through_hole_set_feature_form", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_HLE_COM, &elem_hle_com);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(feat_tree, NULL, elem_hle_com);
    CodexDebugStepStatusLine("through_hole_add_common", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_HLE_TYPE_NEW, &elem_hle_type_new);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(elem_hle_type_new, PRO_HLE_NEW_TYPE_STRAIGHT);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hle_com, NULL, elem_hle_type_new);
    CodexDebugStepStatusLine("through_hole_set_new_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_DIAMETER, &elem_diameter);
    if (status == PRO_TK_NO_ERROR) status = ProElementDoubleSet(elem_diameter, diameter);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hle_com, NULL, elem_diameter);
    CodexDebugStepStatusLine("through_hole_set_diameter", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_HOLE_STD_DEPTH, &elem_hole_std_depth);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hle_com, NULL, elem_hole_std_depth);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HOLE_DEPTH_TO, &elem_hole_depth_to);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hole_std_depth, NULL, elem_hole_depth_to);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HOLE_DEPTH_TO_TYPE, &elem_hole_depth_to_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(elem_hole_depth_to_type, PRO_HLE_STRGHT_THRU_ALL_DEPTH);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hole_depth_to, NULL, elem_hole_depth_to_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HOLE_DEPTH_FROM, &elem_hole_depth_from);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hole_std_depth, NULL, elem_hole_depth_from);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HOLE_DEPTH_FROM_TYPE, &elem_hole_depth_from_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(elem_hole_depth_from_type, PRO_HLE_STRGHT_NONE_DEPTH);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hole_depth_from, NULL, elem_hole_depth_from_type);
    CodexDebugStepStatusLine("through_hole_set_depth", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_HLE_PLACEMENT, &elem_hle_placement);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(feat_tree, NULL, elem_hle_placement);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HLE_PRIM_REF, &elem_hle_prim_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(elem_hle_prim_ref, prim_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hle_placement, NULL, elem_hle_prim_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HLE_PL_TYPE, &elem_hle_pl_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(elem_hle_pl_type, PRO_HLE_PL_TYPE_LIN);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hle_placement, NULL, elem_hle_pl_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HLE_DIM_REF1, &elem_hle_dim_ref1);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(elem_hle_dim_ref1, ref1);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hle_placement, NULL, elem_hle_dim_ref1);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HLE_DIM_DIST1, &elem_hle_dim_dist1);
    if (status == PRO_TK_NO_ERROR) status = ProElementDoubleSet(elem_hle_dim_dist1, 0.0);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hle_placement, NULL, elem_hle_dim_dist1);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HLE_DIM_REF2, &elem_hle_dim_ref2);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(elem_hle_dim_ref2, ref2);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hle_placement, NULL, elem_hle_dim_ref2);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HLE_DIM_DIST2, &elem_hle_dim_dist2);
    if (status == PRO_TK_NO_ERROR) status = ProElementDoubleSet(elem_hle_dim_dist2, 0.0);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hle_placement, NULL, elem_hle_dim_dist2);
    CodexDebugStepStatusLine("through_hole_set_placement", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
    CodexDebugStepStatusLine("through_hole_prepare_create", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureWithoptionsCreate(model_sel, feat_tree, opts, PRO_REGEN_NO_FLAGS, &created_feature, &errors);
    CodexDebugStepStatusLine("through_hole_create_attempt", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("through_hole_feature_created=1");
    }

cleanup:
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", last_step[0] != '\0' ? last_step : "; no debug generated");
    }
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (feat_tree != NULL) ProElementFree(&feat_tree);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    if (prim_sel != NULL) ProSelectionFree(&prim_sel);
    if (ref1_sel != NULL) ProSelectionFree(&ref1_sel);
    if (ref2_sel != NULL) ProSelectionFree(&ref2_sel);
    return status;
}

static ProError CodexCreateCenteredSlotCut(
    ProSolid solid,
    double slot_length,
    double slot_width,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProSelection place_plane_tree_sel = NULL;
    ProSelection orient_plane_tree_sel = NULL;
    ProSelection proj_place_plane_sel = NULL;
    ProSelection datum_proj_refs[2] = {NULL, NULL};
    ProSelection proj_edge_refs[2] = {NULL, NULL};
    ProSurface place_plane_surface = NULL;
    ProSurface orient_plane_surface = NULL;
    ProSurface proj_place_plane_surface = NULL;
    ProMdl current_model = NULL;
    ProReference sketch_plane_ref = NULL;
    ProReference orient_plane_ref = NULL;
    ProModelitem model_item;
    ProFeature feature;
    ProFeatureCreateOptions *opts = NULL;
    ProFeatureCreateOptions *redefine_opts = NULL;
    ProElement root = NULL;
    ProElement feature_type = NULL;
    ProElement curve_type = NULL;
    ProElement std_section = NULL;
    ProElement setup_plane = NULL;
    ProElement sec_plane = NULL;
    ProElement view_dir_elem = NULL;
    ProElement orient_dir_elem = NULL;
    ProElement orient_ref = NULL;
    ProElement created_elemtree = NULL;
    ProElement sketch_element = NULL;
    ProSection cur_sec = NULL;
    ProAsmcomppath comp_path;
    ProElempath sketch_path = NULL;
    ProElempathItem path_items_nested[2];
    char last_step[192] = "";
    double rect_length = slot_length > 0.0 ? slot_length : 30.0;
    double rect_width = slot_width > 0.0 ? slot_width : 10.0;
    double depth_value = 1000.0;
    int projected_ref_ids[2] = {-1, -1};
    int orient_dir = PRO_SEC_ORIENT_DIR_UP;
    int view_dir = PRO_SEC_VIEW_DIR_SIDE_ONE;
    ProErrorlist cut_errors;
    char cut_debug[256] = "";

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&comp_path, 0, sizeof(comp_path));
    memset(&cut_errors, 0, sizeof(cut_errors));
    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }

    CodexAppendDebugFile("mode=official_centered_slot_cut");

    status = CodexFindLargestPlanarSurfaceAndEdges(solid, &proj_place_plane_sel, &proj_edge_refs[0], &proj_edge_refs[1]);
    CodexDebugStepStatusLine("slot_find_largest_body_plane", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindProjectionSurfaceAndEdges(solid, &proj_place_plane_sel, &proj_edge_refs[0], &proj_edge_refs[1]);
    }
    CodexDebugStepStatusLine("slot_find_projection_refs", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindProjectionEdgesAcrossSolid(solid, &proj_edge_refs[0], &proj_edge_refs[1]);
        CodexDebugStepStatusLine("slot_find_projection_refs_global", status, last_step, sizeof(last_step));
    }
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindNamedSurfaceSelection(solid, L"TOP", &datum_proj_refs[0]);
        CodexDebugStepStatusLine("slot_find_datum_proj_ref0", status, last_step, sizeof(last_step));
        if (status == PRO_TK_NO_ERROR)
        {
            status = CodexFindNamedSurfaceSelection(solid, L"RIGHT", &datum_proj_refs[1]);
            CodexDebugStepStatusLine("slot_find_datum_proj_ref1", status, last_step, sizeof(last_step));
        }
        if (status == PRO_TK_NO_ERROR)
        {
            proj_edge_refs[0] = datum_proj_refs[0];
            proj_edge_refs[1] = datum_proj_refs[1];
            datum_proj_refs[0] = NULL;
            datum_proj_refs[1] = NULL;
        }
    }
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    if (proj_place_plane_sel != NULL)
    {
        status = ProSelectionCopy(proj_place_plane_sel, &place_plane_sel);
        CodexDebugStepStatusLine("slot_use_projection_surface_as_place_plane", status, last_step, sizeof(last_step));
        if (status != PRO_TK_NO_ERROR) goto cleanup;
    }
    else
    {
        status = CodexFindDefaultDatumPlaneSelections(solid, &place_plane_sel, &orient_plane_sel);
        CodexDebugStepStatusLine("slot_find_default_planes", status, last_step, sizeof(last_step));
        if (status != PRO_TK_NO_ERROR) goto cleanup;
    }

    if (orient_plane_sel == NULL)
    {
        status = CodexFindNamedSurfaceSelection(solid, L"TOP", &orient_plane_sel);
        CodexDebugStepStatusLine("slot_find_orient_plane", status, last_step, sizeof(last_step));
        if (status != PRO_TK_NO_ERROR) goto cleanup;
    }

    orient_dir = CodexPlaceholderOrientDirChoose(place_plane_sel, orient_plane_sel);

    if (proj_place_plane_sel != NULL)
    {
        status = CodexSelectionToSurface(proj_place_plane_sel, solid, &proj_place_plane_surface);
        CodexDebugStepStatusLine("slot_get_projection_surface", status, last_step, sizeof(last_step));
        if (status != PRO_TK_NO_ERROR) goto cleanup;
    }

    status = CodexSelectionToSurface(place_plane_sel, solid, &place_plane_surface);
    CodexDebugStepStatusLine("slot_get_sec_plane_surface", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexSelectionToSurface(orient_plane_sel, solid, &orient_plane_surface);
    CodexDebugStepStatusLine("slot_get_orient_plane_surface", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexCopySurfaceSelectionOfficial(solid, place_plane_surface, &place_plane_tree_sel);
    CodexDebugStepStatusLine("slot_copy_sec_plane_sel_official", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexCopySurfaceSelectionOfficial(solid, orient_plane_surface, &orient_plane_tree_sel);
    CodexDebugStepStatusLine("slot_copy_orient_plane_sel_official", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    CodexDebugStepStatusLine("slot_alloc_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CURVE, &feature_type);
    CodexDebugStepStatusLine("slot_set_feature_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;
    status = ProElemtreeElementAdd(root, NULL, feature_type);
    CodexDebugStepStatusLine("slot_link_feature_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_CURVE_TYPE, PRO_CURVE_TYPE_SKETCHED, &curve_type);
    CodexDebugStepStatusLine("slot_set_curve_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;
    status = ProElemtreeElementAdd(root, NULL, curve_type);
    CodexDebugStepStatusLine("slot_link_curve_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_SECTION, &std_section);
    CodexDebugStepStatusLine("slot_add_std_section_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;
    status = ProElemtreeElementAdd(root, NULL, std_section);
    CodexDebugStepStatusLine("slot_link_std_section_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &setup_plane);
    CodexDebugStepStatusLine("slot_add_setup_plane_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;
    status = ProElemtreeElementAdd(std_section, NULL, setup_plane);
    CodexDebugStepStatusLine("slot_link_setup_plane_shell", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(place_plane_tree_sel, &sketch_plane_ref);
    CodexDebugStepStatusLine("slot_sec_plane_to_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;
    status = ProElementAlloc(PRO_E_STD_SEC_PLANE, &sec_plane);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(sec_plane, sketch_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(setup_plane, NULL, sec_plane);
    CodexDebugStepStatusLine("slot_set_sec_plane_direct", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, view_dir, &view_dir_elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(setup_plane, NULL, view_dir_elem);
    CodexDebugStepStatusLine("slot_set_view_dir_direct", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, orient_dir, &orient_dir_elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(setup_plane, NULL, orient_dir_elem);
    CodexDebugStepStatusLine("slot_set_orient_dir_direct", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(orient_plane_tree_sel, &orient_plane_ref);
    CodexDebugStepStatusLine("slot_orient_ref_to_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;
    status = ProElementAlloc(PRO_E_STD_SEC_PLANE_ORIENT_REF, &orient_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(orient_ref, orient_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(setup_plane, NULL, orient_ref);
    CodexDebugStepStatusLine("slot_set_orient_ref_direct", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlCurrentGet(&current_model);
    if (status == PRO_TK_NO_ERROR) status = ProMdlToModelitem(current_model, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    CodexDebugStepStatusLine("slot_prepare_model_sel", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    CodexDebugStepStatusLine("slot_prepare_opts", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    CodexDebugStepStatusLine("slot_create_sketch_feature", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureElemtreeExtract(&feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree);
    CodexDebugStepStatusLine("slot_extract_tree", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR)
    {
        path_items_nested[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[0].path_item.elem_id = PRO_E_STD_SECTION;
        path_items_nested[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[1].path_item.elem_id = PRO_E_SKETCHER;
        status = ProElempathDataSet(sketch_path, path_items_nested, 2);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&cur_sec);
    CodexDebugStepStatusLine("slot_get_cur_sec", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSectionEntityFromProjection(cur_sec, proj_edge_refs[0], &projected_ref_ids[0]);
    CodexDebugStepStatusLine("slot_project_ref0", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;
    status = ProSectionEntityFromProjection(cur_sec, proj_edge_refs[1], &projected_ref_ids[1]);
    CodexDebugStepStatusLine("slot_project_ref1", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexPopulateRectangleSectionEntities(cur_sec, rect_length, rect_width);
    CodexDebugStepStatusLine("slot_build_rect", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFinalizeSectionWithTrace("slot", cur_sec, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
    CodexDebugStepStatusLine("slot_prepare_redefine_path", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;
    status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
    CodexDebugStepStatusLine("slot_prepare_redefine_opts", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;
    redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
    status = ProFeatureWithoptionsRedefine(&comp_path, &feature, created_elemtree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    CodexDebugStepStatusLine("slot_redefine_sketch_feature", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    CodexAppendDebugFile("slot_sketch_geometry_persisted=1");
    status = CodexCreateExternalSketchCut(
        solid,
        &feature,
        depth_value,
        PRO_EXT_CR_IN_SIDE_TWO,
        PRO_EXT_MATERIAL_SIDE_TWO,
        &cut_errors,
        cut_debug,
        sizeof(cut_debug));
    if (status == PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("slot_cut_created=1");
    }
    else if (cut_debug[0] != '\0')
    {
        CodexAppendDebugFile(cut_debug);
    }

cleanup:
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", last_step[0] != '\0' ? last_step : "; no debug generated");
    }
    if (redefine_opts != NULL) ProArrayFree((ProArray *)&redefine_opts);
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (place_plane_tree_sel != NULL) ProSelectionFree(&place_plane_tree_sel);
    if (orient_plane_tree_sel != NULL) ProSelectionFree(&orient_plane_tree_sel);
    if (proj_place_plane_sel != NULL) ProSelectionFree(&proj_place_plane_sel);
    if (datum_proj_refs[0] != NULL) ProSelectionFree(&datum_proj_refs[0]);
    if (datum_proj_refs[1] != NULL) ProSelectionFree(&datum_proj_refs[1]);
    if (proj_edge_refs[0] != NULL) ProSelectionFree(&proj_edge_refs[0]);
    if (proj_edge_refs[1] != NULL) ProSelectionFree(&proj_edge_refs[1]);
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    if (sketch_path != NULL) ProElempathFree(&sketch_path);
    if (created_elemtree != NULL) ProFeatureElemtreeFree(&feature, created_elemtree);
    if (root != NULL) ProElementFree(&root);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    return status;
}

static ProError CodexCreateRevolveCutFromNamedPlanes(
    ProSolid solid,
    double angle_value,
    const wchar_t *place_plane_name,
    const wchar_t *orient_plane_name,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status = PRO_TK_NO_ERROR;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProSelection place_plane_tree_sel = NULL;
    ProSelection orient_plane_tree_sel = NULL;
    ProSelection proj_refs[2] = {NULL, NULL};
    ProSelection proj_surface_sel = NULL;
    ProSelection proj_edge_refs[2] = {NULL, NULL};
    ProSurface place_plane_surface = NULL;
    ProSurface orient_plane_surface = NULL;
    ProReference sketch_plane_ref = NULL;
    ProReference orient_plane_ref = NULL;
    ProModelitem model_item;
    ProFeature revolve_feature;
    ProFeatureCreateOptions *opts = NULL;
    ProFeatureCreateOptions *redefine_opts = NULL;
    ProElement root = NULL;
    ProElement e_feature_form = NULL;
    ProElement e_solid_type = NULL;
    ProElement e_remove_material = NULL;
    ProElement e_feat_form_is_thin = NULL;
    ProElement e_std_direction = NULL;
    ProElement e_std_matrlside = NULL;
    ProElement e_std_section = NULL;
    ProElement e_std_sec_setup_plane = NULL;
    ProElement e_std_sec_plane = NULL;
    ProElement e_std_sec_plane_view_dir = NULL;
    ProElement e_std_sec_plane_orient_dir = NULL;
    ProElement e_std_sec_plane_orient_ref = NULL;
    ProElement e_revolve_axis_opt = NULL;
    ProElement e_rev_angle = NULL;
    ProElement e_rev_angle_from = NULL;
    ProElement e_rev_angle_from_type = NULL;
    ProElement e_rev_angle_to = NULL;
    ProElement e_rev_angle_to_type = NULL;
    ProElement e_rev_angle_to_val = NULL;
    ProElement created_elemtree = NULL;
    ProElement sketch_element = NULL;
    ProSection section = NULL;
    ProElempath sketch_path = NULL;
    ProElempathItem path_items_nested[2];
    ProAsmcomppath comp_path;
    int projected_ref_ids[2] = {-1, -1};
    double source_anchor_x = 0.0;
    double source_anchor_y = 0.0;
    int source_has_x = 0;
    int source_has_y = 0;
    double runtime_anchor_x = 0.0;
    double runtime_anchor_y = 0.0;
    int runtime_has_x = 0;
    int runtime_has_y = 0;
    char stage_log[1024] = "";

    memset(&errors, 0, sizeof(errors));
    memset(&revolve_feature, 0, sizeof(revolve_feature));
    memset(&comp_path, 0, sizeof(comp_path));
    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }

    CodexAppendDebugFile("mode=official_internal_revolve_cut_json");
    CodexSetRevolveSectionJsonTranslation(0, 0.0, 0.0);

    status = CodexFindNamedDatumPlaneReferenceSelection(solid, place_plane_name, &place_plane_sel, stage_log, sizeof(stage_log));
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "find_revolve_place_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFindNamedDatumPlaneReferenceSelection(solid, orient_plane_name, &orient_plane_sel, stage_log, sizeof(stage_log));
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "find_revolve_orient_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexSelectionToSurface(place_plane_sel, solid, &place_plane_surface);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_revolve_place_surface", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexSelectionToSurface(orient_plane_sel, solid, &orient_plane_surface);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_revolve_orient_surface", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexCopySurfaceSelectionOfficial(solid, place_plane_surface, &place_plane_tree_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "copy_revolve_place_sel", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexCopySurfaceSelectionOfficial(solid, orient_plane_surface, &orient_plane_tree_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "copy_revolve_orient_sel", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_alloc_root", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_FEATURE_FORM, PRO_REVOLVE, &e_feature_form);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_form);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_set_form", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_EXT_SURF_CUT_SOLID_TYPE, PRO_REV_FEAT_TYPE_SOLID, &e_solid_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_solid_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_set_solid_type", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_REMOVE_MATERIAL, PRO_REV_MATERIAL_REMOVE, &e_remove_material);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_remove_material);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_set_remove_material", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_FEAT_FORM_IS_THIN, PRO_REV_FEAT_FORM_NO_THIN, &e_feat_form_is_thin);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feat_form_is_thin);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_set_no_thin", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_STD_DIRECTION, 1, &e_std_direction);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_direction);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_set_direction", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_STD_MATRLSIDE, 2, &e_std_matrlside);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_matrlside);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_set_material_side", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_SECTION, &e_std_section);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_add_std_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &e_std_sec_setup_plane);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_section, NULL, e_std_sec_setup_plane);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_add_setup_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(place_plane_tree_sel, &sketch_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_PLANE, &e_std_sec_plane);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(e_std_sec_plane, sketch_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_set_sec_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, PRO_SEC_VIEW_DIR_SIDE_ONE, &e_std_sec_plane_view_dir);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_view_dir);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_set_view_dir", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, CodexPlaceholderOrientDirChoose(place_plane_sel, orient_plane_sel), &e_std_sec_plane_orient_dir);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_orient_dir);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_set_orient_dir", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(orient_plane_tree_sel, &orient_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_PLANE_ORIENT_REF, &e_std_sec_plane_orient_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(e_std_sec_plane_orient_ref, orient_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_orient_ref);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_set_orient_ref", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_REVOLVE_AXIS_OPT, PRO_REV_AXIS_INT_REF, &e_revolve_axis_opt);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_revolve_axis_opt);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_set_axis_opt", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_REV_ANGLE, &e_rev_angle);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_rev_angle);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_REV_ANGLE_FROM, &e_rev_angle_from);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_rev_angle, NULL, e_rev_angle_from);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_REV_ANGLE_FROM_TYPE, PRO_REV_ANG_FROM_NONE, &e_rev_angle_from_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_rev_angle_from, NULL, e_rev_angle_from_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_REV_ANGLE_TO, &e_rev_angle_to);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_rev_angle, NULL, e_rev_angle_to);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_REV_ANGLE_TO_TYPE, PRO_REV_ANG_TO_ANGLE, &e_rev_angle_to_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_rev_angle_to, NULL, e_rev_angle_to_type);
    if (status == PRO_TK_NO_ERROR) status = CodexElementDouble(PRO_E_REV_ANGLE_TO_VAL, angle_value, &e_rev_angle_to_val);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_rev_angle_to, NULL, e_rev_angle_to_val);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_set_angle", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &revolve_feature, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_create_incomplete_feature", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureElemtreeExtract(&revolve_feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree);
    if (status == PRO_TK_NO_ERROR) status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR)
    {
        path_items_nested[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[0].path_item.elem_id = PRO_E_STD_SECTION;
        path_items_nested[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[1].path_item.elem_id = PRO_E_SKETCHER;
        status = ProElempathDataSet(sketch_path, path_items_nested, 2);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_get_sketch_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSectionEntityFromProjection(section, place_plane_sel, &projected_ref_ids[0]);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_project_ref0_place_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindNamedProjectionPlaneSelection(solid, place_plane_name, &proj_refs[0]);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_prepare_proj_ref0_fallback", status);
        CodexCheckpointDebug(stage_log);
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProSectionEntityFromProjection(section, proj_refs[0], &projected_ref_ids[0]);
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_project_ref0_fallback", status);
            CodexCheckpointDebug(stage_log);
        }
    }
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendText(stage_log, sizeof(stage_log), "; revolve_projection_ref0_optional_skip");
        CodexCheckpointDebug(stage_log);
        status = PRO_TK_NO_ERROR;
    }
    if (status == PRO_TK_NO_ERROR)
    {
        ProError proj_surface_status = CodexFindLargestPlanarSurfaceAndEdges(
            solid,
            &proj_surface_sel,
            &proj_edge_refs[0],
            &proj_edge_refs[1]);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_find_projection_surface", proj_surface_status);
        CodexCheckpointDebug(stage_log);
        if (proj_surface_status == PRO_TK_NO_ERROR && proj_surface_sel != NULL)
        {
            proj_surface_status = ProSectionEntityFromProjection(section, proj_surface_sel, &projected_ref_ids[1]);
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_project_ref1_surface", proj_surface_status);
            CodexCheckpointDebug(stage_log);
        }
        if (proj_surface_status != PRO_TK_NO_ERROR)
        {
            proj_surface_status = CodexProjectSecondaryReferencePlane(
                solid,
                section,
                place_plane_name,
                orient_plane_name,
                &projected_ref_ids[1]);
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_project_ref1_fallback", proj_surface_status);
            CodexCheckpointDebug(stage_log);
        }
        if (proj_surface_status != PRO_TK_NO_ERROR)
        {
            CodexAppendText(stage_log, sizeof(stage_log), "; revolve_projection_ref1_optional_skip");
            CodexCheckpointDebug(stage_log);
        }
    }

    CodexInferLoadedRevolveProjectionAnchor(
        &source_anchor_x,
        &source_has_x,
        &source_anchor_y,
        &source_has_y);

    if (projected_ref_ids[0] >= 0 || projected_ref_ids[1] >= 0)
    {
        int proj_index;
        for (proj_index = 0; proj_index < 2; ++proj_index)
        {
            int entity_id = projected_ref_ids[proj_index];
            Pro2dEntdef *projected_entity = NULL;
            if (entity_id < 0)
            {
                continue;
            }
            if (ProSectionEntityGet(section, entity_id, &projected_entity) != PRO_TK_NO_ERROR || projected_entity == NULL)
            {
                continue;
            }
            if (projected_entity->type == PRO_2D_LINE || projected_entity->type == PRO_2D_CENTER_LINE)
            {
                Pro2dLinedef *line = (Pro2dLinedef *)projected_entity;
                if (!runtime_has_x && fabs(line->end1[0] - line->end2[0]) <= 1e-6)
                {
                    runtime_anchor_x = line->end1[0];
                    runtime_has_x = 1;
                }
                if (!runtime_has_y && fabs(line->end1[1] - line->end2[1]) <= 1e-6)
                {
                    runtime_anchor_y = line->end1[1];
                    runtime_has_y = 1;
                }
            }
        }
    }

    if ((source_has_x && runtime_has_x) || (source_has_y && runtime_has_y))
    {
        double dx = (source_has_x && runtime_has_x) ? (runtime_anchor_x - source_anchor_x) : 0.0;
        double dy = (source_has_y && runtime_has_y) ? (runtime_anchor_y - source_anchor_y) : 0.0;
        CodexSetRevolveSectionJsonTranslation(1, dx, dy);
        {
            char anchor_line[192];
            snprintf(
                anchor_line,
                sizeof(anchor_line),
                "revolve_anchor_align=1;source=(%.6f,%.6f);runtime=(%.6f,%.6f);delta=(%.6f,%.6f)",
                source_anchor_x,
                source_anchor_y,
                runtime_anchor_x,
                runtime_anchor_y,
                dx,
                dy);
            CodexAppendText(stage_log, sizeof(stage_log), "; ");
            CodexAppendText(stage_log, sizeof(stage_log), anchor_line);
            CodexCheckpointDebug(stage_log);
        }
    }

    status = CodexPopulateSectionForBuilder(section, CodexBuildRevolveSectionJsonSection, 0.0, 0.0);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_build_section_json", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementSpecialvalueSet(sketch_element, (ProAppData)section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_set_section_back", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
    if (status == PRO_TK_NO_ERROR)
    {
        redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
        status = ProFeatureWithoptionsRedefine(&comp_path, &revolve_feature, created_elemtree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "revolve_redefine_feature", status);
    CodexCheckpointDebug(stage_log);

cleanup:
    CodexSetRevolveSectionJsonTranslation(0, 0.0, 0.0);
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
    if (created_elemtree != NULL) ProFeatureElemtreeFree(&revolve_feature, created_elemtree);
    if (root != NULL) ProElementFree(&root);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    if (place_plane_tree_sel != NULL) ProSelectionFree(&place_plane_tree_sel);
    if (orient_plane_tree_sel != NULL) ProSelectionFree(&orient_plane_tree_sel);
    if (proj_refs[0] != NULL) ProSelectionFree(&proj_refs[0]);
    if (proj_refs[1] != NULL) ProSelectionFree(&proj_refs[1]);
    if (proj_surface_sel != NULL) ProSelectionFree(&proj_surface_sel);
    if (proj_edge_refs[0] != NULL) ProSelectionFree(&proj_edge_refs[0]);
    if (proj_edge_refs[1] != NULL) ProSelectionFree(&proj_edge_refs[1]);
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    return status;
}

#if 0
static ProError CodexCreateHelicalSweepCutFromLoadedJson(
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
    ProSelection proj_refs[2] = {NULL, NULL};
    ProElement root = NULL;
    ProElement elem = NULL;
    ProElement spine_elem = NULL;
    ProElement spine_setup = NULL;
    ProElement spine_plane_shell = NULL;
    ProElement section_elem = NULL;
    ProElement section_setup = NULL;
    ProElement sweep_attr = NULL;
    ProElement created_elemtree = NULL;
    ProElement created_elemtree_after1st = NULL;
    ProElement sketch_element = NULL;
    ProElempath sketch_path = NULL;
    ProElempathItem sketch_path_items[2];
    ProSection section = NULL;
    ProAsmcomppath comp_path;
    ProSelection place_plane_tree_sel = NULL;
    ProSelection orient_plane_tree_sel = NULL;
    ProReference axis_ref = NULL;
    ProReference sketch_plane_ref = NULL;
    ProReference orient_plane_ref = NULL;
    wchar_t feature_name[PRO_NAME_SIZE];
    wchar_t place_plane_name[PRO_NAME_SIZE];
    wchar_t orient_plane_name[PRO_NAME_SIZE];
    int axis_feature_id = -1;
    int orient_dir_value = PRO_SEC_ORIENT_DIR_UP;
    int projected_ref_ids[2] = {-1, -1};
    char stage_log[2048] = "";

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&model_item, 0, sizeof(model_item));
    memset(&comp_path, 0, sizeof(comp_path));
    if (out_errors != NULL) memset(out_errors, 0, sizeof(*out_errors));

    ProStringToWstring(feature_name, "CDEX_STAGED_3D_SWEEP_CUT");
    ProStringToWstring(place_plane_name, "RIGHT");
    ProStringToWstring(orient_plane_name, "FRONT");
    if (g_codex_helical_sweep_profile.reference[0] != '\0')
    {
        ProStringToWstring(place_plane_name, g_codex_helical_sweep_profile.reference);
    }
    if (g_codex_helical_sweep_profile.orient_reference[0] != '\0')
    {
        ProStringToWstring(orient_plane_name, g_codex_helical_sweep_profile.orient_reference);
    }

    CodexAppendDebugFile("mode=staged_3d_sweep_cut");

    if (!g_codex_helical_sweep_loaded)
    {
        status = PRO_TK_BAD_CONTEXT;
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "staged_3d_sweep_json_not_loaded", status);
        goto cleanup;
    }

    status = CodexFindNamedSurfaceSelection(solid, place_plane_name, &place_plane_sel);
    if (status == PRO_TK_NO_ERROR) status = CodexFindNamedSurfaceSelection(solid, orient_plane_name, &orient_plane_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "staged_3d_sweep_find_planes", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    orient_dir_value = CodexPlaceholderOrientDirChoose(place_plane_sel, orient_plane_sel);

    if (g_codex_last_helical_axis_feature_id > 0)
    {
        status = CodexFindAxisSelectionFromFeatureId(solid, g_codex_last_helical_axis_feature_id, &axis_sel);
        if (status == PRO_TK_NO_ERROR)
        {
            axis_feature_id = g_codex_last_helical_axis_feature_id;
            CodexAppendText(stage_log, sizeof(stage_log), "; staged_3d_axis=reuse_last_created");
        }
    }
    if (status != PRO_TK_NO_ERROR || axis_sel == NULL)
    {
        status = CodexCreateAxisFromRightAndFront(solid, &axis_feature_id);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "staged_3d_axis_feature_create", status);
        CodexCheckpointDebug(stage_log);
        if (status != PRO_TK_NO_ERROR) goto cleanup;
        status = CodexFindAxisSelectionFromFeatureId(solid, axis_feature_id, &axis_sel);
        if (status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(stage_log, sizeof(stage_log), "; staged_3d_axis=new_axis_from_right_front");
        }
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "staged_3d_sweep_find_axis", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionCopy(place_plane_sel, &place_plane_tree_sel);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionCopy(orient_plane_sel, &orient_plane_tree_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "staged_3d_copy_plane_refs", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CUT, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEATURE_FORM, PRO_SWEEP, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_FEATURE_NAME, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementWstringSet(elem, feature_name);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "staged_3d_sweep_root", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_SWEEP_SPINE, &spine_elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, spine_elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_SETUP, &spine_setup);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(spine_elem, NULL, spine_setup);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_METHOD, PRO_SEC_SKETCH, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(spine_setup, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SECTION_PLANE, &spine_plane_shell);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(spine_setup, NULL, spine_plane_shell);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionToReference(place_plane_tree_sel, &sketch_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_PLANE, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(elem, sketch_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(spine_plane_shell, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, PRO_SEC_VIEW_DIR_SIDE_ONE, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(spine_plane_shell, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, orient_dir_value, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(spine_plane_shell, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionToReference(orient_plane_tree_sel, &orient_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_PLANE_ORIENT_REF, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(elem, orient_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(spine_plane_shell, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "staged_3d_sweep_spine_setup", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_SWEEP_SECTION, &section_elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, section_elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_SETUP, &section_setup);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(section_elem, NULL, section_setup);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_METHOD, PRO_SEC_SKETCH, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(section_setup, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "staged_3d_sweep_section_setup", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_EXT_SURF_CUT_SOLID_TYPE, 917, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_REMOVE_MATERIAL, 916, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEAT_FORM_IS_THIN, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_MATRLSIDE, 2, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementDouble(PRO_E_THICKNESS, 0.0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SWP_ATTR, &sweep_attr);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, sweep_attr);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_END_SRF_ATTR, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_attr, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "staged_3d_sweep_core_flags", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "staged_3d_sweep_create_incomplete", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureElemtreeExtract(&feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree);
    if (status == PRO_TK_NO_ERROR) status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR)
    {
        sketch_path_items[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        sketch_path_items[0].path_item.elem_id = PRO_E_SWEEP_SPINE;
        sketch_path_items[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        sketch_path_items[1].path_item.elem_id = PRO_E_SKETCHER;
        status = ProElempathDataSet(sketch_path, sketch_path_items, 2);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "staged_3d_sweep_get_spine_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    projected_ref_ids[0] = -1;
    projected_ref_ids[1] = -1;
    status = CodexFindNamedProjectionPlaneSelection(solid, orient_plane_name, &proj_refs[0]);
    if (status == PRO_TK_NO_ERROR) status = ProSectionEntityFromProjection(section, proj_refs[0], &projected_ref_ids[0]);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendText(stage_log, sizeof(stage_log), "; staged_3d_spine_proj0_skip");
        status = PRO_TK_NO_ERROR;
    }
    if (axis_sel != NULL)
    {
        ProError secondary_status = ProSectionEntityFromProjection(section, axis_sel, &projected_ref_ids[1]);
        if (secondary_status != PRO_TK_NO_ERROR)
        {
            CodexAppendText(stage_log, sizeof(stage_log), "; staged_3d_spine_axis_proj_skip");
        }
    }
    CodexSetOpenPathProjectionContext(1, projected_ref_ids[0], projected_ref_ids[1], 0.0, 0.0);
    status = CodexPopulateHelicalPathSectionFromSplitJson(section, 0.0, 0.0);
    CodexSetOpenPathProjectionContext(0, -1, -1, 0.0, 0.0);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueSet(sketch_element, (ProAppData)section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "staged_3d_sweep_define_spine", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    if (redefine_opts == NULL)
    {
        status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
        if (status == PRO_TK_NO_ERROR) redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
    }
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsRedefine(NULL, &feature, created_elemtree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "staged_3d_sweep_redefine_spine", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    if (sketch_path != NULL)
    {
        ProElempathFree(&sketch_path);
        sketch_path = NULL;
    }
    if (created_elemtree != NULL)
    {
        ProFeatureElemtreeFree(&feature, created_elemtree);
        created_elemtree = NULL;
    }

    status = ProFeatureElemtreeExtract(&feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree_after1st);
    if (status == PRO_TK_NO_ERROR) status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR)
    {
        sketch_path_items[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        sketch_path_items[0].path_item.elem_id = PRO_E_SWEEP_SECTION;
        sketch_path_items[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        sketch_path_items[1].path_item.elem_id = PRO_E_SKETCHER;
        status = ProElempathDataSet(sketch_path, sketch_path_items, 2);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree_after1st, sketch_path, &sketch_element);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "staged_3d_sweep_get_profile_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    projected_ref_ids[0] = -1;
    projected_ref_ids[1] = -1;
    status = CodexFindNamedProjectionPlaneSelection(solid, orient_plane_name, &proj_refs[0]);
    if (status == PRO_TK_NO_ERROR) status = ProSectionEntityFromProjection(section, proj_refs[0], &projected_ref_ids[0]);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendText(stage_log, sizeof(stage_log), "; staged_3d_profile_proj0_skip");
        status = PRO_TK_NO_ERROR;
    }
    if (status == PRO_TK_NO_ERROR)
    {
        ProError secondary_status = CodexProjectSecondaryReferencePlane(
            solid,
            section,
            place_plane_name,
            orient_plane_name,
            &projected_ref_ids[1]);
        if (secondary_status != PRO_TK_NO_ERROR)
        {
            CodexAppendText(stage_log, sizeof(stage_log), "; staged_3d_profile_proj1_skip");
        }
    }
    CodexSetClosedProfileProjectionContext(1, projected_ref_ids[0], projected_ref_ids[1]);
    status = CodexPopulateHelicalProfileSectionFromSplitJson(section, 0.0, 0.0);
    CodexSetClosedProfileProjectionContext(0, -1, -1);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueSet(sketch_element, (ProAppData)section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "staged_3d_sweep_define_profile", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureWithoptionsRedefine(NULL, &feature, created_elemtree_after1st, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "staged_3d_sweep_redefine_profile", status);
    CodexCheckpointDebug(stage_log);

    ProError status = PRO_TK_NO_ERROR;
    ProErrorlist errors;
    ProFeature feature;
    ProFeatureCreateOptions *opts = NULL;
    ProFeatureCreateOptions *redefine_opts = NULL;
    ProModelitem model_item;
    ProSelection model_sel = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProSelection cylinder_surface_sel = NULL;
    ProSelection axis_sel = NULL;
    ProSelection proj_refs[2] = {NULL, NULL};
    ProElement root = NULL;
    ProElement elem = NULL;
    ProElement frame_comp = NULL;
    ProElement frame_traj_arr = NULL;
    ProElement frame_traj = NULL;
    ProElement frame_traj_select = NULL;
    ProElement frame_curve_collection = NULL;
    ProElement frame_setup = NULL;
    ProElement frame_normal = NULL;
    ProElement frame_orient = NULL;
    ProElement frame_user_x = NULL;
    ProElement path_comp = NULL;
    ProElement path_setup = NULL;
    ProElement std_section = NULL;
    ProElement profile_setup = NULL;
    ProElement hlswp_arr = NULL;
    ProElement hlswp_cmps = NULL;
    ProElement revolve_axis = NULL;
    ProElement created_elemtree = NULL;
    ProElement created_elemtree_after1st = NULL;
    ProElement sketch_element = NULL;
    ProElempath sketch_path = NULL;
    ProElempathItem sketch_path_items[2];
    ProSection section = NULL;
    ProAsmcomppath comp_path;
    wchar_t place_plane_name[PRO_NAME_SIZE];
    wchar_t orient_plane_name[PRO_NAME_SIZE];
    wchar_t helical_feature_name[PRO_NAME_SIZE];
    char stage_log[2048] = "";
    int axis_feature_id = -1;
    int projected_ref_ids[3] = {-1, -1, -1};
    int orient_dir_value = PRO_SEC_ORIENT_DIR_UP;
    int remove_material_value = 916;
    ProReference axis_ref = NULL;

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&model_item, 0, sizeof(model_item));
    memset(&comp_path, 0, sizeof(comp_path));
    ProStringToWstring(place_plane_name, "TOP");
    ProStringToWstring(orient_plane_name, "RIGHT");
    ProStringToWstring(helical_feature_name, "CODEX_HELICAL_SWEEP");

    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }

    if (!g_codex_helical_sweep_loaded)
    {
        if (debug_log != NULL && debug_log_size > 0)
        {
            snprintf(debug_log, debug_log_size, "; helical_sweep_json_not_loaded");
        }
        return PRO_TK_BAD_CONTEXT;
    }

    if (g_codex_helical_sweep_profile.reference[0] != '\0')
    {
        ProStringToWstring(place_plane_name, g_codex_helical_sweep_profile.reference);
    }
    if (g_codex_helical_sweep_profile.orient_reference[0] != '\0')
    {
        ProStringToWstring(orient_plane_name, g_codex_helical_sweep_profile.orient_reference);
    }

    status = CodexFindNamedSurfaceSelection(solid, place_plane_name, &place_plane_sel);
    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexFindNamedSurfaceSelection(solid, orient_plane_name, &orient_plane_sel);
    }
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindModelPlaneSurfaceSelections(solid, &place_plane_sel, &orient_plane_sel);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_find_planes", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    orient_dir_value = CodexPlaceholderOrientDirChoose(place_plane_sel, orient_plane_sel);
    CodexCheckpointDebug(stage_log);

    if (g_codex_last_helical_axis_feature_id > 0)
    {
        status = CodexFindAxisSelectionFromFeatureId(solid, g_codex_last_helical_axis_feature_id, &axis_sel);
        if (status == PRO_TK_NO_ERROR && axis_sel != NULL)
        {
            axis_feature_id = g_codex_last_helical_axis_feature_id;
            CodexAppendText(stage_log, sizeof(stage_log), "; helical_axis=reuse_last_created");
        }
    }
    else
    {
        status = PRO_TK_E_NOT_FOUND;
    }
    if (status != PRO_TK_NO_ERROR || axis_sel == NULL)
    {
        status = CodexCreateDatumAxisFromNamedPlanes(solid, L"RIGHT", L"FRONT", &axis_feature_id);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_axis_feature_create", status);
        CodexCheckpointDebug(stage_log);
        if (status == PRO_TK_NO_ERROR)
        {
            status = CodexFindAxisSelectionFromFeatureId(solid, axis_feature_id, &axis_sel);
        }
        if (status == PRO_TK_NO_ERROR && axis_sel != NULL)
        {
            CodexAppendText(stage_log, sizeof(stage_log), "; helical_axis=new_axis_from_right_front");
        }
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_find_axis", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CUT, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEATURE_FORM, PRO_SWEEP, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_SWEEP_TYPE, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_FEATURE_NAME, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementWstringSet(elem, helical_feature_name);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_root", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    if (status == PRO_TK_NO_ERROR) status = ProSelectionToReference(axis_sel, &axis_ref);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_axis_ref", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_HLSWP_SWP_SECTION, &path_comp);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, path_comp);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SEC_USE_SKETCH, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(path_comp, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &path_setup);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(path_comp, NULL, path_setup);
    if (status == PRO_TK_NO_ERROR) status = CodexElementSelection(PRO_E_STD_SEC_PLANE, place_plane_sel, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(path_setup, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, PRO_SEC_VIEW_DIR_SIDE_ONE, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(path_setup, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, orient_dir_value, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(path_setup, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementSelection(PRO_E_STD_SEC_PLANE_ORIENT_REF, orient_plane_sel, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(path_setup, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_path_setup", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_EXT_SURF_CUT_SOLID_TYPE, 917, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    remove_material_value = atoi(g_codex_helical_sweep_profile.remove_material);
    if (remove_material_value == 0)
    {
        remove_material_value = 916;
    }
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_REMOVE_MATERIAL, remove_material_value, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEAT_FORM_IS_THIN, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_MATRLSIDE, 2, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementDouble(PRO_E_THICKNESS, 0.0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_core_flags", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_SECTION, &std_section);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, std_section);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SEC_USE_SKETCH, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(std_section, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &profile_setup);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(std_section, NULL, profile_setup);
    if (status == PRO_TK_NO_ERROR) status = CodexElementSelection(PRO_E_STD_SEC_PLANE, place_plane_sel, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(profile_setup, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, PRO_SEC_VIEW_DIR_SIDE_ONE, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(profile_setup, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, orient_dir_value, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(profile_setup, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementSelection(PRO_E_STD_SEC_PLANE_ORIENT_REF, orient_plane_sel, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(profile_setup, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_profile_setup", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_HLSWP_SK_ORIENT_OPT, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_HLSWP_SKET_FLIP_OPT, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_REVOLVE_AXIS, &revolve_axis);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(revolve_axis, axis_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, revolve_axis);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_REVOLVE_AXIS_OPT, -1, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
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
    if (status == PRO_TK_NO_ERROR) status = CodexElementDouble(PRO_E_HLSWP_DBL_PARAM, 0.0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(hlswp_cmps, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementDouble(PRO_E_HLSWP_REF_VALUE, 0.0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(hlswp_cmps, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_HLSWP_SEC_OPT, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_END_SRF_ATTR, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_HLSWP_HAND_OPT, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_HLSWP_HLX_CRV_OPT, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_pitch_block", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_axis_setup", status);
    CodexCheckpointDebug(stage_log);

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_prepare_create", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_create_incomplete", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureElemtreeExtract(&feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_extract_after_create", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR)
    {
        sketch_path_items[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        sketch_path_items[0].path_item.elem_id = PRO_E_HLSWP_SWP_SECTION;
        sketch_path_items[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        sketch_path_items[1].path_item.elem_id = PRO_E_SKETCHER;
        status = ProElempathDataSet(sketch_path, sketch_path_items, 2);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_get_path_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFindNamedProjectionPlaneSelection(solid, orient_plane_name, &proj_refs[0]);
    if (status == PRO_TK_NO_ERROR) status = ProSectionEntityFromProjection(section, proj_refs[0], &projected_ref_ids[0]);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendText(stage_log, sizeof(stage_log), "; helical_path_proj0_skip");
        status = PRO_TK_NO_ERROR;
    }
    if (axis_sel != NULL)
    {
        ProError axis_proj_status = ProSectionEntityFromProjection(section, axis_sel, &projected_ref_ids[2]);
        if (axis_proj_status != PRO_TK_NO_ERROR)
        {
            CodexAppendText(stage_log, sizeof(stage_log), "; helical_path_axis_proj_skip");
        }
    }
    {
        int entity_index;
        CodexOpenPathSeedData seed;
        CodexOpenPathSeedDataInit(&seed);
        for (entity_index = 0; entity_index < g_codex_helical_sweep_profile.path_section.entity_count && status == PRO_TK_NO_ERROR; ++entity_index)
        {
            const CodexHelicalSweepEntity *entity = &g_codex_helical_sweep_profile.path_section.entities[entity_index];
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
                if (status == PRO_TK_NO_ERROR && entity->projection != 1)
                {
                    CodexOpenPathSeedDataAddLine(&seed, entity_id, entity->x1, entity->y1, entity->x2, entity->y2);
                }
            }
            else if (entity->kind == CODEX_HLSWP_ENTITY_ARC)
            {
                Pro2dArcdef arc;
                memset(&arc, 0, sizeof(arc));
                arc.type = PRO_2D_ARC;
                arc.center[0] = entity->center_x;
                arc.center[1] = entity->center_y;
                arc.radius = entity->radius;
                arc.start_angle = entity->start_angle;
                arc.end_angle = entity->end_angle;
                status = ProSectionEntityAdd(section, (Pro2dEntdef *)&arc, &entity_id);
                if (status == PRO_TK_NO_ERROR)
                {
                    CodexOpenPathSeedDataAddArc(&seed, entity_id, entity->center_x, entity->center_y, entity->radius);
                }
            }
        }
        if (status == PRO_TK_NO_ERROR)
        {
            status = CodexAddOpenPathSweepSpineDimensions(section, &seed, "helical_path_spine");
        }
        if (status == PRO_TK_NO_ERROR)
        {
            status = CodexFinalizeOpenPathSectionRegenerateOnlyWithTrace("helical_path_spine", section, stage_log, sizeof(stage_log));
        }
    }
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueSet(sketch_element, (ProAppData)section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_define_path", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
    if (status == PRO_TK_NO_ERROR) redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsRedefine(&comp_path, &feature, created_elemtree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_redefine_path", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    ProElempathFree(&sketch_path);
    sketch_path = NULL;
    section = NULL;

    status = ProFeatureElemtreeExtract(&feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree_after1st);
    if (status == PRO_TK_NO_ERROR) status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR)
    {
        ProElempathItem profile_path_items[2];
        profile_path_items[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        profile_path_items[0].path_item.elem_id = PRO_E_STD_SECTION;
        profile_path_items[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        profile_path_items[1].path_item.elem_id = PRO_E_SKETCHER;
        status = ProElempathDataSet(sketch_path, profile_path_items, 2);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree_after1st, sketch_path, &sketch_element);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_get_profile_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFindNamedProjectionPlaneSelection(solid, orient_plane_name, &proj_refs[0]);
    if (status == PRO_TK_NO_ERROR) status = ProSectionEntityFromProjection(section, proj_refs[0], &projected_ref_ids[0]);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendText(stage_log, sizeof(stage_log), "; helical_profile_proj0_skip");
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
            CodexAppendText(stage_log, sizeof(stage_log), "; helical_profile_proj1_skip");
        }
    }
    {
        int horiz_ref_id = -1;
        int vert_ref_id = -1;
        int first_line_id = -1;
        double first_start_x = 0.0;
        double first_start_y = 0.0;
        double first_line_length = 0.0;
        int entity_index;
        horiz_ref_id = projected_ref_ids[0];
        vert_ref_id = projected_ref_ids[1];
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
            else if (entity->kind == CODEX_HLSWP_ENTITY_ARC)
            {
                Pro2dArcdef arc;
                memset(&arc, 0, sizeof(arc));
                arc.type = PRO_2D_ARC;
                arc.center[0] = entity->center_x;
                arc.center[1] = entity->center_y;
                arc.radius = entity->radius;
                arc.start_angle = entity->start_angle;
                arc.end_angle = entity->end_angle;
                status = ProSectionEntityAdd(section, (Pro2dEntdef *)&arc, &entity_id);
            }
        }
        if (status == PRO_TK_NO_ERROR)
        {
            status = CodexFinalizeHelicalProfileNativeSketchWithTrace(
                "helical_profile_native",
                section,
                horiz_ref_id,
                vert_ref_id,
                first_line_id,
                first_start_x,
                first_start_y,
                first_line_length,
                stage_log,
                sizeof(stage_log));
        }
    }
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueSet(sketch_element, (ProAppData)section);
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsRedefine(&comp_path, &feature, created_elemtree_after1st, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_redefine_profile", status);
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
    if (created_elemtree_after1st != NULL) ProFeatureElemtreeFree(&feature, created_elemtree_after1st);
    if (root != NULL) ProElementFree(&root);
    if (axis_sel != NULL) ProSelectionFree(&axis_sel);
    if (cylinder_surface_sel != NULL) ProSelectionFree(&cylinder_surface_sel);
    if (proj_refs[0] != NULL) ProSelectionFree(&proj_refs[0]);
    if (proj_refs[1] != NULL) ProSelectionFree(&proj_refs[1]);
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    return status;
}

static ProError CodexCreateMinimalSweepExperimentFromLoadedJson(
    ProSolid solid,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status = PRO_TK_NO_ERROR;
    ProErrorlist errors;
    ProFeature feature;
    ProFeatureCreateOptions *opts = NULL;
    ProModelitem model_item;
    ProSelection model_sel = NULL;
    ProSelection axis_sel = NULL;
    ProElement root = NULL;
    ProElement elem = NULL;
    ProElement frame_comp = NULL;
    ProElement frame_traj_arr = NULL;
    ProElement frame_traj = NULL;
    ProElement frame_traj_select = NULL;
    ProElement frame_curve_collection = NULL;
    ProElement frame_setup = NULL;
    ProElement profile_comp = NULL;
    ProElement profile_section = NULL;
    ProElement sweep_attr = NULL;
    ProCollection traj_collection = NULL;
    ProCrvcollinstr traj_instr = NULL;
    ProReference traj_ref = NULL;
    wchar_t feature_name[PRO_NAME_SIZE];
    char stage_log[2048] = "";
    int axis_feature_id = -1;

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&model_item, 0, sizeof(model_item));
    ProStringToWstring(feature_name, "CODEX_SWEEP_MINIMAL");

    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }

    status = CodexCreateDatumAxisFromNamedPlanes(solid, L"RIGHT", L"FRONT", &axis_feature_id);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "minimal_axis_feature_create", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexFindAxisSelectionFromFeatureId(solid, axis_feature_id, &axis_sel);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "minimal_find_axis", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CUT, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEATURE_FORM, PRO_SWEEP, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_SWEEP_TYPE, PRO_SWEEP_TYPE_MULTI_TRAJ, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_FEATURE_NAME, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementWstringSet(elem, feature_name);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "minimal_root", status);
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
    if (status == PRO_TK_NO_ERROR) status = ProSelectionToReference(axis_sel, &traj_ref);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "minimal_traj_ref", status);
    CodexCheckpointDebug(stage_log);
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
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "minimal_frame_comp", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_EXT_SURF_CUT_SOLID_TYPE, 917, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_REMOVE_MATERIAL, 916, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEAT_FORM_IS_THIN, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_MATRLSIDE, 2, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementDouble(PRO_E_THICKNESS, 0.0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "minimal_flags", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_SWEEP_PROF_COMP, &profile_comp);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, profile_comp);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_SWP_SEC_TYPE, PRO_SWEEP_CONST_SECTION, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(profile_comp, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SWEEP_SECTION, &profile_section);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(profile_comp, NULL, profile_section);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_METHOD, PRO_SEC_SKETCH, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(profile_section, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "minimal_profile_comp", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_SWP_ATTR, &sweep_attr);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, sweep_attr);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_END_SRF_ATTR, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_attr, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "minimal_swp_attr", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "minimal_prepare_create", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "minimal_create_incomplete", status);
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
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (root != NULL) ProElementFree(&root);
    if (axis_sel != NULL) ProSelectionFree(&axis_sel);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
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

    ProStringToWstring(feature_name, "CDEX_SPIRAL_SWEEP_CUT");
    ProStringToWstring(place_plane_name, "RIGHT");
    ProStringToWstring(orient_plane_name, "FRONT");

    CodexAppendDebugFile("mode=curve_driven_sweep_cut");

    if (g_codex_last_helical_path_feature_id <= 0)
    {
        status = PRO_TK_E_NOT_FOUND;
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "sweep_find_path_curve_feature", status);
        goto cleanup;
    }

    status = CodexFindCurveSelectionFromFeatureId(solid, g_codex_last_helical_path_feature_id, &traj_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "sweep_find_path_curve_feature", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFindNamedSurfaceSelection(solid, place_plane_name, &place_plane_sel);
    if (status == PRO_TK_NO_ERROR) status = CodexFindNamedSurfaceSelection(solid, orient_plane_name, &orient_plane_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "sweep_find_planes", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    orient_dir_value = CodexPlaceholderOrientDirChoose(place_plane_sel, orient_plane_sel);

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CUT, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEATURE_FORM, PRO_SWEEP, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_SWEEP_TYPE, PRO_SWEEP_TYPE_MULTI_TRAJ, &elem);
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
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_REMOVE_MATERIAL, 916, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEAT_FORM_IS_THIN, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_MATRLSIDE, 2, &elem);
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

#endif
#include "codex_sweep_ops.inc"

static ProError CodexPopulateCircleSection(ProSection section, double diameter, double unused_value)
{
    ProError status;
    ProWSecerror sec_errors = NULL;
    Pro2dCircledef circle;
    int entity_id;
    ProSectionShape shape = PRO_SECSHAPE_EMPTY;
    char debug_line[128];

    (void)unused_value;
    memset(&circle, 0, sizeof(circle));
    circle.type = PRO_2D_CIRCLE;
    circle.center[0] = 0.0;
    circle.center[1] = 0.0;
    circle.radius = diameter / 2.0;

    status = ProSectionEntityAdd(section, (Pro2dEntdef *)&circle, &entity_id);
    snprintf(debug_line, sizeof(debug_line), "circle_entity_add=%d; radius=%.3f", (int)status, circle.radius);
    CodexAppendDebugFile(debug_line);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSectionEpsilonSet(section, 0.1);
    snprintf(debug_line, sizeof(debug_line), "circle_epsilon_set=%d", (int)status);
    CodexAppendDebugFile(debug_line);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSecerrorAlloc(&sec_errors);
    snprintf(debug_line, sizeof(debug_line), "circle_secerror_alloc=%d", (int)status);
    CodexAppendDebugFile(debug_line);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSectionAutodim(section, &sec_errors);
    snprintf(debug_line, sizeof(debug_line), "circle_autodim=%d", (int)status);
    CodexAppendDebugFile(debug_line);
    if (status != PRO_TK_NO_ERROR)
    {
        ProSecerrorFree(&sec_errors);
        return status;
    }

    status = ProSectionRegenerate(section, &sec_errors);
    snprintf(debug_line, sizeof(debug_line), "circle_regenerate=%d", (int)status);
    CodexAppendDebugFile(debug_line);
    ProSecerrorFree(&sec_errors);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSectionShapeGet(section, &shape);
    snprintf(debug_line, sizeof(debug_line), "circle_shape_get=%d; shape=%d", (int)status, (int)shape);
    CodexAppendDebugFile(debug_line);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    return PRO_TK_NO_ERROR;
}

static ProError CodexBuildCircleSection(ProSection *section, double diameter, double unused_value)
{
    ProError status = ProSection2DAlloc(section);

    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexPopulateCircleSection(*section, diameter, unused_value);
    if (status != PRO_TK_NO_ERROR)
    {
        ProSectionFree(section);
    }

    return status;
}

static ProError CodexPopulateBracketSection(ProSection section, double length, double width)
{
    ProError status;
    ProWSecerror sec_errors = NULL;
    Pro2dLinedef line;
    Pro2dCircledef circle;
    int entity_id;
    double half_length;
    double half_width;
    double slot_half_width;
    double slot_bottom_y;
    double hole_offset_x;
    double hole_center_y;
    double top_hole_center_y;
    double hole_radius;
    double base_size;
    double center_slot_half_width;
    double center_slot_half_height;
    double center_slot_y;
    ProSectionShape shape = PRO_SECSHAPE_EMPTY;
    Pro2dPnt points[8];
    Pro2dPnt center_slot[4];
    int point_index;

    if (length <= 0.0 || width <= 0.0)
    {
        return PRO_TK_BAD_INPUTS;
    }

    half_length = length / 2.0;
    half_width = width / 2.0;
    slot_half_width = length / 6.0;
    slot_bottom_y = half_width - (width / 3.0);
    hole_offset_x = length / 4.0;
    hole_center_y = -width / 6.0;
    top_hole_center_y = half_width - (width / 6.0);
    base_size = length < width ? length : width;
    hole_radius = base_size / 12.0;
    center_slot_half_width = length / 8.0;
    center_slot_half_height = width / 10.0;
    center_slot_y = -width / 24.0;
    if (hole_radius <= 0.0)
    {
        return PRO_TK_BAD_INPUTS;
    }

    points[0][0] = -half_length;
    points[0][1] = -half_width;
    points[1][0] = half_length;
    points[1][1] = -half_width;
    points[2][0] = half_length;
    points[2][1] = half_width;
    points[3][0] = slot_half_width;
    points[3][1] = half_width;
    points[4][0] = slot_half_width;
    points[4][1] = slot_bottom_y;
    points[5][0] = -slot_half_width;
    points[5][1] = slot_bottom_y;
    points[6][0] = -slot_half_width;
    points[6][1] = half_width;
    points[7][0] = -half_length;
    points[7][1] = half_width;

    memset(&line, 0, sizeof(line));
    line.type = PRO_2D_LINE;

    for (point_index = 0; point_index < 8; point_index++)
    {
        int next_index = (point_index + 1) % 8;

        line.end1[0] = points[point_index][0];
        line.end1[1] = points[point_index][1];
        line.end2[0] = points[next_index][0];
        line.end2[1] = points[next_index][1];

        status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }
    }

    memset(&circle, 0, sizeof(circle));
    circle.type = PRO_2D_CIRCLE;
    circle.center[0] = -hole_offset_x;
    circle.center[1] = hole_center_y;
    circle.radius = hole_radius;
    status = ProSectionEntityAdd(section, (Pro2dEntdef *)&circle, &entity_id);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    circle.center[0] = -hole_offset_x;
    circle.center[1] = top_hole_center_y;
    status = ProSectionEntityAdd(section, (Pro2dEntdef *)&circle, &entity_id);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    circle.center[0] = hole_offset_x;
    circle.center[1] = top_hole_center_y;
    status = ProSectionEntityAdd(section, (Pro2dEntdef *)&circle, &entity_id);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    center_slot[0][0] = -center_slot_half_width;
    center_slot[0][1] = center_slot_y - center_slot_half_height;
    center_slot[1][0] = center_slot_half_width;
    center_slot[1][1] = center_slot_y - center_slot_half_height;
    center_slot[2][0] = center_slot_half_width;
    center_slot[2][1] = center_slot_y + center_slot_half_height;
    center_slot[3][0] = -center_slot_half_width;
    center_slot[3][1] = center_slot_y + center_slot_half_height;

    for (point_index = 0; point_index < 4; point_index++)
    {
        int next_index = (point_index + 1) % 4;

        line.end1[0] = center_slot[point_index][0];
        line.end1[1] = center_slot[point_index][1];
        line.end2[0] = center_slot[next_index][0];
        line.end2[1] = center_slot[next_index][1];

        status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }
    }

    circle.center[0] = hole_offset_x;
    circle.center[1] = hole_center_y;
    status = ProSectionEntityAdd(section, (Pro2dEntdef *)&circle, &entity_id);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSectionEpsilonSet(section, 0.1);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSecerrorAlloc(&sec_errors);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSectionAutodim(section, &sec_errors);
    if (status != PRO_TK_NO_ERROR)
    {
        ProSecerrorFree(&sec_errors);
        return status;
    }

    status = ProSectionRegenerate(section, &sec_errors);
    ProSecerrorFree(&sec_errors);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSectionShapeGet(section, &shape);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    if (shape == PRO_SECSHAPE_EMPTY)
    {
        return PRO_TK_GENERAL_ERROR;
    }

    return PRO_TK_NO_ERROR;
}

static ProError CodexBuildBracketSection(ProSection *section, double length, double width)
{
    ProError status = ProSection2DAlloc(section);

    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexPopulateBracketSection(*section, length, width);
    if (status != PRO_TK_NO_ERROR)
    {
        ProSectionFree(section);
    }

    return status;
}

static ProError CodexPopulateRibSectionEntities(ProSection section, double length, double width)
{
    ProError status;
    Pro2dLinedef line;
    int entity_id;
    double rib_height;
    double rib_width;
    double rib_gap;
    double slot_half_width;
    double slot_bottom_y;
    double half_width;
    double left_center_x;
    double right_center_x;
    ProSectionShape shape = PRO_SECSHAPE_EMPTY;
    Pro2dPnt left_rect[4];
    Pro2dPnt right_rect[4];
    int point_index;

    if (length <= 0.0 || width <= 0.0)
    {
        return PRO_TK_BAD_INPUTS;
    }

    slot_half_width = length / 6.0;
    half_width = width / 2.0;
    slot_bottom_y = half_width - (width / 3.0);
    rib_height = (half_width - slot_bottom_y) * 0.9;
    rib_width = length / 24.0;
    rib_gap = length / 8.0;
    left_center_x = -rib_gap / 2.0;
    right_center_x = rib_gap / 2.0;

    if (rib_width <= 0.0 || rib_height <= 0.0 || rib_gap <= 0.0 || rib_gap >= (slot_half_width * 1.5))
    {
        return PRO_TK_BAD_INPUTS;
    }

    left_rect[0][0] = left_center_x - rib_width / 2.0;
    left_rect[0][1] = slot_bottom_y;
    left_rect[1][0] = left_center_x + rib_width / 2.0;
    left_rect[1][1] = slot_bottom_y;
    left_rect[2][0] = left_center_x + rib_width / 2.0;
    left_rect[2][1] = slot_bottom_y + rib_height;
    left_rect[3][0] = left_center_x - rib_width / 2.0;
    left_rect[3][1] = slot_bottom_y + rib_height;

    right_rect[0][0] = right_center_x - rib_width / 2.0;
    right_rect[0][1] = slot_bottom_y;
    right_rect[1][0] = right_center_x + rib_width / 2.0;
    right_rect[1][1] = slot_bottom_y;
    right_rect[2][0] = right_center_x + rib_width / 2.0;
    right_rect[2][1] = slot_bottom_y + rib_height;
    right_rect[3][0] = right_center_x - rib_width / 2.0;
    right_rect[3][1] = slot_bottom_y + rib_height;

    memset(&line, 0, sizeof(line));
    line.type = PRO_2D_LINE;

    for (point_index = 0; point_index < 4; point_index++)
    {
        int next_index = (point_index + 1) % 4;
        line.end1[0] = left_rect[point_index][0];
        line.end1[1] = left_rect[point_index][1];
        line.end2[0] = left_rect[next_index][0];
        line.end2[1] = left_rect[next_index][1];
        status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }
    }

    for (point_index = 0; point_index < 4; point_index++)
    {
        int next_index = (point_index + 1) % 4;
        line.end1[0] = right_rect[point_index][0];
        line.end1[1] = right_rect[point_index][1];
        line.end2[0] = right_rect[next_index][0];
        line.end2[1] = right_rect[next_index][1];
        status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }
    }

    return PRO_TK_NO_ERROR;
}

static ProError CodexFinalizeRibSection(ProSection section)
{
    ProError status;
    ProWSecerror sec_errors = NULL;
    ProSectionShape shape = PRO_SECSHAPE_EMPTY;

    status = ProSectionEpsilonSet(section, 0.1);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSecerrorAlloc(&sec_errors);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSectionAutodim(section, &sec_errors);
    if (status != PRO_TK_NO_ERROR)
    {
        ProSecerrorFree(&sec_errors);
        return status;
    }

    status = ProSectionRegenerate(section, &sec_errors);
    ProSecerrorFree(&sec_errors);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSectionShapeGet(section, &shape);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    if (shape == PRO_SECSHAPE_EMPTY)
    {
        return PRO_TK_GENERAL_ERROR;
    }

    return PRO_TK_NO_ERROR;
}

static ProError CodexPopulateRibSection(ProSection section, double length, double width)
{
    ProError status = CodexPopulateRibSectionEntities(section, length, width);

    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    return CodexFinalizeRibSection(section);
}

static ProError CodexBuildRibSection(ProSection *section, double length, double width)
{
    ProError status = ProSection2DAlloc(section);

    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexPopulateRibSection(*section, length, width);
    if (status != PRO_TK_NO_ERROR)
    {
        ProSectionFree(section);
    }

    return status;
}

typedef ProError (*CodexSectionBuilderFn)(ProSection *section, double primary_size, double secondary_size);

static ProError CodexPopulateSectionForBuilder(
    ProSection section,
    CodexSectionBuilderFn section_builder,
    double primary_size,
    double secondary_size)
{
    if (section == NULL || section_builder == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    if (section_builder == CodexBuildRectangleSection)
    {
        return CodexPopulateRectangleSection(section, primary_size, secondary_size);
    }
    if (section_builder == CodexBuildCircleSection)
    {
        return CodexPopulateCircleSection(section, primary_size, secondary_size);
    }
    if (section_builder == CodexBuildHexagonSection)
    {
        return CodexPopulateHexagonSection(section, primary_size, secondary_size);
    }
    if (section_builder == CodexBuildLSection)
    {
        return CodexPopulateLSection(section, primary_size, secondary_size);
    }
    if (section_builder == CodexBuildProfileJsonSection)
    {
        return CodexPopulateProfileJsonSection(section, primary_size, secondary_size);
    }
    if (section_builder == CodexBuildHelicalPathSection)
    {
        return CodexPopulateHelicalPathSection(section, primary_size, secondary_size);
    }
    if (section_builder == CodexBuildHelicalPathSectionFromSplitJson)
    {
        return CodexPopulateHelicalPathSectionFromSplitJson(section, primary_size, secondary_size);
    }
    if (section_builder == CodexBuildHelicalProfileSection)
    {
        return CodexPopulateHelicalProfileSection(section, primary_size, secondary_size);
    }
    if (section_builder == CodexBuildHelicalProfileSectionFromSplitJson)
    {
        return CodexPopulateHelicalProfileSectionFromSplitJson(section, primary_size, secondary_size);
    }
    if (section_builder == CodexBuildRevolveSectionJsonSection)
    {
        return CodexPopulateRevolveSectionJsonSection(section, primary_size, secondary_size);
    }
    if (section_builder == CodexBuildRibSection)
    {
        return CodexPopulateRibSection(section, primary_size, secondary_size);
    }

    return PRO_TK_NOT_IMPLEMENTED;
}

static ProError CodexBuildSketchedCurveTree(
    ProSelection sketch_plane_sel,
    ProSelection orient_plane_sel,
    int orient_dir_value,
    ProSection section,
    ProElement *root)
{
    ProError status;
    ProElement feature_type = NULL;
    ProElement curve_type = NULL;
    ProElement std_section = NULL;
    ProElement setup_plane = NULL;
    ProElement sketcher = NULL;
    ProElement std_section_children[2];
    ProElement root_children[3];
    int view_dir_value = PRO_SEC_VIEW_DIR_SIDE_ONE;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, root);
    CodexAppendDebugStatus("build_tree.alloc_root", status);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    CodexAppendDebugFile("build_curve_tree=use_named_surface_selections");

    status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CURVE, &feature_type);
    CodexAppendDebugStatus("build_tree.feature_type", status);
    if (status != PRO_TK_NO_ERROR) return status;
    status = CodexElementInt(PRO_E_CURVE_TYPE, PRO_CURVE_TYPE_SKETCHED, &curve_type);
    CodexAppendDebugStatus("build_tree.curve_type", status);
    if (status != PRO_TK_NO_ERROR) return status;
    status = ProElementAlloc(PRO_E_STD_SECTION, &std_section);
    CodexAppendDebugStatus("build_tree.alloc_std_section", status);
    if (status != PRO_TK_NO_ERROR) return status;
    status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &setup_plane);
    CodexAppendDebugStatus("build_tree.alloc_setup_plane", status);
    if (status != PRO_TK_NO_ERROR) return status;
    status = CodexElemtreeValueElementAdd(setup_plane, PRO_E_STD_SEC_PLANE, PRO_VALUE_TYPE_SELECTION, (ProAppData)sketch_plane_sel);
    CodexAppendDebugStatus("build_tree.set_sec_plane_direct", status);
    if (status != PRO_TK_NO_ERROR) return status;
    status = CodexElemtreeValueElementAdd(setup_plane, PRO_E_STD_SEC_PLANE_VIEW_DIR, PRO_VALUE_TYPE_INT, (ProAppData)&view_dir_value);
    CodexAppendDebugStatus("build_tree.set_view_dir_direct", status);
    if (status != PRO_TK_NO_ERROR) return status;
    status = CodexElemtreeValueElementAdd(setup_plane, PRO_E_STD_SEC_PLANE_ORIENT_DIR, PRO_VALUE_TYPE_INT, (ProAppData)&orient_dir_value);
    CodexAppendDebugStatus("build_tree.set_orient_dir_direct", status);
    if (status != PRO_TK_NO_ERROR) return status;
    status = CodexElemtreeValueElementAdd(setup_plane, PRO_E_STD_SEC_PLANE_ORIENT_REF, PRO_VALUE_TYPE_SELECTION, (ProAppData)orient_plane_sel);
    CodexAppendDebugStatus("build_tree.set_orient_ref_direct", status);
    if (status != PRO_TK_NO_ERROR) return status;
    status = CodexElementPointer(PRO_E_SKETCHER, (ProAppData)section, &sketcher);
    CodexAppendDebugStatus("build_tree.set_sketcher", status);
    if (status != PRO_TK_NO_ERROR) return status;

    std_section_children[0] = setup_plane;
    std_section_children[1] = sketcher;
    status = CodexSetChildren(std_section, std_section_children, 2);
    CodexAppendDebugStatus("build_tree.link_std_section_shell", status);
    if (status != PRO_TK_NO_ERROR) return status;

    root_children[0] = feature_type;
    root_children[1] = curve_type;
    root_children[2] = std_section;
    status = CodexSetChildren(*root, root_children, 3);
    CodexAppendDebugStatus("build_tree.link_root", status);
    return status;
}

static ProError CodexBuildMinimalSketchedCurveTree(ProElement *root)
{
    ProError status;
    ProElement feature_type = NULL;
    ProElement curve_type = NULL;
    ProElement root_children[2];

    status = ProElementAlloc(PRO_E_FEATURE_TREE, root);
    CodexAppendDebugStatus("minimal_tree.alloc_root", status);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CURVE, &feature_type);
    CodexAppendDebugStatus("minimal_tree.feature_type", status);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexElementInt(PRO_E_CURVE_TYPE, PRO_CURVE_TYPE_SKETCHED, &curve_type);
    CodexAppendDebugStatus("minimal_tree.curve_type", status);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    root_children[0] = feature_type;
    root_children[1] = curve_type;
    status = CodexSetChildren(*root, root_children, 2);
    CodexAppendDebugStatus("minimal_tree.link_root", status);
    return status;
}

static ProError CodexBuildStagedSketchCurveTree(
    ProSelection sketch_plane_sel,
    ProSelection orient_plane_sel,
    int orient_dir_value,
    ProElement *root)
{
    ProError status;
    ProElement feature_type = NULL;
    ProElement curve_type = NULL;
    ProElement std_section = NULL;
    ProElement setup_plane = NULL;
    ProElement sec_plane = NULL;
    ProElement view_dir = NULL;
    ProElement orient_dir = NULL;
    ProElement orient_ref = NULL;
    int view_dir_value = PRO_SEC_VIEW_DIR_SIDE_ONE;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, root);
    CodexDebugStepStatusLine("second_staged_alloc_root", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CURVE, &feature_type);
    CodexDebugStepStatusLine("second_staged_set_feature_type", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexElementInt(PRO_E_CURVE_TYPE, PRO_CURVE_TYPE_SKETCHED, &curve_type);
    CodexDebugStepStatusLine("second_staged_set_curve_type", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProElementAlloc(PRO_E_STD_SECTION, &std_section);
    CodexDebugStepStatusLine("second_staged_add_std_section_alloc", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProElemtreeElementAdd(*root, NULL, std_section);
    CodexDebugStepStatusLine("second_staged_link_std_section_root", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &setup_plane);
    CodexDebugStepStatusLine("second_staged_add_setup_plane_alloc", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProElemtreeElementAdd(std_section, NULL, setup_plane);
    CodexDebugStepStatusLine("second_staged_link_setup_plane_shell", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexElementSelection(PRO_E_STD_SEC_PLANE, sketch_plane_sel, &sec_plane);
    CodexDebugStepStatusLine("second_staged_set_sec_plane_alloc", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    status = ProElemtreeElementAdd(setup_plane, NULL, sec_plane);
    CodexDebugStepStatusLine("second_staged_set_sec_plane_direct", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, view_dir_value, &view_dir);
    CodexDebugStepStatusLine("second_staged_set_view_dir_alloc", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    status = ProElemtreeElementAdd(setup_plane, NULL, view_dir);
    CodexDebugStepStatusLine("second_staged_set_view_dir_direct", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, orient_dir_value, &orient_dir);
    CodexDebugStepStatusLine("second_staged_set_orient_dir_alloc", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    status = ProElemtreeElementAdd(setup_plane, NULL, orient_dir);
    CodexDebugStepStatusLine("second_staged_set_orient_dir_direct", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexElementSelection(PRO_E_STD_SEC_PLANE_ORIENT_REF, orient_plane_sel, &orient_ref);
    CodexDebugStepStatusLine("second_staged_set_orient_ref_alloc", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    status = ProElemtreeElementAdd(setup_plane, NULL, orient_ref);
    CodexDebugStepStatusLine("second_staged_set_orient_ref_direct", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    CodexDebugStepStatusLine("second_staged_link_setup_plane", PRO_TK_NO_ERROR, NULL, 0);

    CodexAppendDebugFile("second_staged_skip_precreate_sketcher=1");

    status = ProElemtreeElementAdd(*root, NULL, feature_type);
    CodexDebugStepStatusLine("second_staged_link_feature_type", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProElemtreeElementAdd(*root, NULL, curve_type);
    CodexDebugStepStatusLine("second_staged_link_curve_type", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    CodexDebugStepStatusLine("second_staged_link_std_section_shell", PRO_TK_NO_ERROR, NULL, 0);

    CodexAppendDebugFile("second_staged_curve_tree_ready=0(NO_ERROR)");
    return PRO_TK_NO_ERROR;
}

static ProError CodexExtractSketchSection(
    ProFeature *feature,
    ProElement *created_elemtree,
    ProElement *sketch_element,
    ProSection *section)
{
    ProError status;
    ProElempath path = NULL;
    ProElempathItem path_items[] = {
        {PRO_ELEM_PATH_ITEM_TYPE_ID, PRO_E_STD_SECTION},
        {PRO_ELEM_PATH_ITEM_TYPE_ID, PRO_E_SKETCHER}};

    if (created_elemtree == NULL || *created_elemtree == NULL)
    {
        status = ProFeatureElemtreeExtract(feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, created_elemtree);
        CodexAppendDebugStatus("extract_tree", status);
        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }
    }

    status = ProElempathAlloc(&path);
    CodexAppendDebugStatus("extract_path_alloc", status);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProElempathDataSet(path, path_items, 2);
    CodexAppendDebugStatus("extract_path_set", status);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProElemtreeElementGet(*created_elemtree, path, sketch_element);
        CodexAppendDebugStatus("extract_sketch_elem", status);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProElementSpecialvalueGet(*sketch_element, NULL, (ProAppData *)section);
        CodexAppendDebugStatus("extract_sketch_handle", status);
    }

    ProElempathFree(&path);
    return status;
}

static ProError CodexSolidToSelection(ProSolid solid, ProSelection *selection)
{
    ProError status;
    ProModelitem model_item;

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    return ProSelectionAlloc(NULL, &model_item, selection);
}

static ProError CodexOwnerSelectionFromReference(
    ProSolid solid,
    ProSelection reference_sel,
    ProSelection *model_sel_out)
{
    ProError status;
    ProAsmcomppath comp_path;
    ProModelitem ref_model_item;
    ProModelitem owner_model_item;

    if (solid == NULL || reference_sel == NULL || model_sel_out == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *model_sel_out = NULL;
    memset(&comp_path, 0, sizeof(comp_path));
    memset(&ref_model_item, 0, sizeof(ref_model_item));
    memset(&owner_model_item, 0, sizeof(owner_model_item));

    status = ProSelectionAsmcomppathGet(reference_sel, &comp_path);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSelectionModelitemGet(reference_sel, &ref_model_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProMdlToModelitem(ref_model_item.owner, &owner_model_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    if (ref_model_item.owner == (ProMdl)solid)
    {
        return ProSelectionAlloc(NULL, &owner_model_item, model_sel_out);
    }

    return ProSelectionAlloc(&comp_path, &owner_model_item, model_sel_out);
}

static ProError CodexFindNamedSurfaceSelection(
    ProSolid solid,
    const wchar_t *name,
    ProSelection *selection)
{
    ProError status;
    ProModelitem model_item;

    status = ProModelitemByNameInit((ProMdl)solid, PRO_SURFACE, (wchar_t *)name, &model_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSelectionAlloc(NULL, &model_item, selection);
    return status;
}

static ProError CodexFindNamedCsysSelection(
    ProSolid solid,
    const wchar_t *name,
    ProSelection *selection)
{
    ProError status;
    ProModelitem model_item;

    status = ProModelitemByNameInit((ProMdl)solid, PRO_CSYS, (wchar_t *)name, &model_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    return ProSelectionAlloc(NULL, &model_item, selection);
}

static const char *CodexDatumReferenceKindLabel(CodexDatumReferenceKind kind)
{
    switch (kind)
    {
    case CODEX_DATUM_REF_PLANAR_SURFACE:
        return "planar_surface";
    case CODEX_DATUM_REF_CSYS:
        return "csys";
    default:
        return "unknown";
    }
}

static ProError CodexInspectReferenceSelectionKind(
    ProSolid solid,
    ProSelection selection,
    CodexDatumReferenceKind *kind_out,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProModelitem model_item;
    ProSurface surface = NULL;
    ProSrftype surface_type;
    char local_log[256] = "";

    if (selection == NULL || kind_out == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *kind_out = CODEX_DATUM_REF_UNKNOWN;
    memset(&model_item, 0, sizeof(model_item));

    status = ProSelectionModelitemGet(selection, &model_item);
    CodexAppendStageStatus(local_log, sizeof(local_log), "inspect_ref_modelitem", status);
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    if (model_item.type == PRO_SURFACE)
    {
        status = CodexSelectionToSurface(selection, solid, &surface);
        CodexAppendStageStatus(local_log, sizeof(local_log), "inspect_ref_surface_cast", status);
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProSurfaceTypeGet(surface, &surface_type);
            CodexAppendStageStatus(local_log, sizeof(local_log), "inspect_ref_surface_type", status);
        }
        if (status == PRO_TK_NO_ERROR && surface_type == PRO_SRF_PLANE)
        {
            *kind_out = CODEX_DATUM_REF_PLANAR_SURFACE;
        }
        else if (status == PRO_TK_NO_ERROR)
        {
            status = PRO_TK_BAD_INPUTS;
            CodexAppendText(local_log, sizeof(local_log), "; inspect_ref_non_planar_surface");
        }
    }
    else if (model_item.type == PRO_CSYS)
    {
        *kind_out = CODEX_DATUM_REF_CSYS;
        status = PRO_TK_NO_ERROR;
    }
    else
    {
        status = PRO_TK_BAD_INPUTS;
        {
            char fragment[96];
            snprintf(fragment, sizeof(fragment), "; inspect_ref_unsupported_type=%d", model_item.type);
            CodexAppendText(local_log, sizeof(local_log), fragment);
        }
    }

cleanup:
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s; inspect_ref_kind=%s", local_log, CodexDatumReferenceKindLabel(*kind_out));
    }
    return status;
}

static ProError CodexResolveNamedDatumReference(
    ProSolid solid,
    const wchar_t *name,
    ProSelection *selection_out,
    CodexDatumReferenceKind *kind_out,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    char local_log[512] = "";
    char inspect_log[256] = "";

    if (selection_out == NULL || kind_out == NULL || name == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *selection_out = NULL;
    *kind_out = CODEX_DATUM_REF_UNKNOWN;

    status = CodexFindNamedDatumPlaneReferenceSelection(
        solid,
        name,
        selection_out,
        local_log,
        sizeof(local_log));
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindNamedCsysSelection(solid, name, selection_out);
        CodexAppendStageStatus(local_log, sizeof(local_log), "resolve_named_csys_fallback", status);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexInspectReferenceSelectionKind(
            solid,
            *selection_out,
            kind_out,
            inspect_log,
            sizeof(inspect_log));
        if (inspect_log[0] != '\0')
        {
            CodexAppendText(local_log, sizeof(local_log), "; ");
            CodexAppendText(local_log, sizeof(local_log), inspect_log);
        }
    }
    if (status != PRO_TK_NO_ERROR && *selection_out != NULL)
    {
        ProSelectionFree(selection_out);
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", local_log);
    }
    return status;
}

static ProError CodexCreateDatumPlaneFromNamedReference(
    ProSolid solid,
    const wchar_t *reference_name,
    double offset_value,
    const wchar_t *feature_name,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProSelection reference_sel = NULL;
    CodexDatumReferenceKind reference_kind = CODEX_DATUM_REF_UNKNOWN;
    char resolve_log[512] = "";
    char create_log[512] = "";
    char local_log[1200] = "";

    if (reference_name == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    CodexAppendDebugFile("datum_from_ref=resolve_reference_begin");
    status = CodexResolveNamedDatumReference(
        solid,
        reference_name,
        &reference_sel,
        &reference_kind,
        resolve_log,
        sizeof(resolve_log));
    CodexAppendStageStatus(local_log, sizeof(local_log), "datum_from_ref_resolve", status);
    if (resolve_log[0] != '\0')
    {
        CodexAppendText(local_log, sizeof(local_log), "; ");
        CodexAppendText(local_log, sizeof(local_log), resolve_log);
    }

    if (status == PRO_TK_NO_ERROR && reference_kind != CODEX_DATUM_REF_PLANAR_SURFACE)
    {
        status = PRO_TK_BAD_INPUTS;
        CodexAppendText(local_log, sizeof(local_log), "; datum_from_ref_requires_planar_surface_reference");
    }

    if (status == PRO_TK_NO_ERROR)
    {
        char offset_line[128];
        snprintf(offset_line, sizeof(offset_line), "datum_from_ref_offset=%.3f", offset_value);
        CodexAppendDebugFile(offset_line);
        status = CodexCreateOffsetDatumPlaneSelection(
            solid,
            reference_sel,
            offset_value,
            feature_name,
            NULL,
            create_log,
            sizeof(create_log));
        CodexAppendStageStatus(local_log, sizeof(local_log), "datum_from_ref_create", status);
        if (create_log[0] != '\0')
        {
            CodexAppendText(local_log, sizeof(local_log), "; ");
            CodexAppendText(local_log, sizeof(local_log), create_log);
        }
    }

    if (reference_sel != NULL)
    {
        ProSelectionFree(&reference_sel);
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", local_log);
    }
    return status;
}

static ProError CodexCreateChainedOffsetDatumPlanes(
    ProSolid solid,
    const wchar_t *reference_name,
    double offset1,
    double offset2,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    char local_log[1400] = "";
    char first_log[512] = "";
    char second_log[512] = "";
    wchar_t first_plane_name[64];

    if (solid == NULL || reference_name == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    swprintf(first_plane_name, sizeof(first_plane_name) / sizeof(first_plane_name[0]), L"CDEX_CHAIN_PLANE_1");

    status = CodexCreateDatumPlaneFromNamedReference(
        solid,
        reference_name,
        offset1,
        first_plane_name,
        first_log,
        sizeof(first_log));
    CodexAppendStageStatus(local_log, sizeof(local_log), "chain_plane_first", status);
    if (first_log[0] != '\0')
    {
        CodexAppendText(local_log, sizeof(local_log), "; ");
        CodexAppendText(local_log, sizeof(local_log), first_log);
    }
    if (status != PRO_TK_NO_ERROR)
    {
        if (debug_log != NULL && debug_log_size > 0)
        {
            snprintf(debug_log, debug_log_size, "%s", local_log);
        }
        return status;
    }

    status = CodexCreateDatumPlaneFromNamedReference(
        solid,
        first_plane_name,
        offset2,
        L"CDEX_CHAIN_PLANE_2",
        second_log,
        sizeof(second_log));
    CodexAppendStageStatus(local_log, sizeof(local_log), "chain_plane_second", status);
    if (second_log[0] != '\0')
    {
        CodexAppendText(local_log, sizeof(local_log), "; ");
        CodexAppendText(local_log, sizeof(local_log), second_log);
    }

    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", local_log);
    }
    return status;
}

static void CodexProbeNamedModelitemSelection(
    ProSolid solid,
    ProType type,
    const wchar_t *name,
    char *debug_log,
    size_t debug_log_size,
    const char *label)
{
    ProError status;
    ProModelitem model_item;
    ProSelection selection = NULL;
    char fragment[160];

    status = ProModelitemByNameInit((ProMdl)solid, type, (wchar_t *)name, &model_item);
    snprintf(
        fragment,
        sizeof(fragment),
        "; probe_%s_by_name=%d(%s)",
        label,
        status,
        CodexErrorLabel(status));
    CodexAppendText(debug_log, debug_log_size, fragment);

    if (status == PRO_TK_NO_ERROR)
    {
        status = ProSelectionAlloc(NULL, &model_item, &selection);
        snprintf(
            fragment,
            sizeof(fragment),
            "; probe_%s_sel=%d(%s)",
            label,
            status,
            CodexErrorLabel(status));
        CodexAppendText(debug_log, debug_log_size, fragment);
    }

    if (selection != NULL)
    {
        ProSelectionFree(&selection);
    }
}

static ProError CodexFindDefaultDatumPlaneSelections(
    ProSolid solid,
    ProSelection *place_plane,
    ProSelection *orient_plane)
{
    ProError status;

    status = CodexFindNamedSurfaceSelection(solid, L"FRONT", place_plane);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexFindNamedSurfaceSelection(solid, L"TOP", orient_plane);
    if (status != PRO_TK_NO_ERROR)
    {
        ProSelectionFree(place_plane);
        return status;
    }

    return status;
}

typedef struct CodexPlaneScanContext
{
    ProSolid solid;
    ProSelection plane_selections[2];
    int plane_count;
} CodexPlaneScanContext;

typedef struct CodexEdgeReferenceContext
{
    ProSolid solid;
    ProSurface surface;
    ProSelection selections[32];
    double directions[32][3];
    double lengths[32];
    double centers[32][3];
    double min_z[32];
    double max_z[32];
    int count;
} CodexEdgeReferenceContext;

typedef struct CodexEdgeYSortRecord
{
    int edge_id;
    ProEnttype curve_type;
    double center_y;
    double metric_value;
} CodexEdgeYSortRecord;

typedef struct CodexEdgeYSortContext
{
    ProSolid solid;
    ProSurface surface;
    CodexEdgeYSortRecord records[4096];
    int record_count;
    int seen_ids[4096];
    int seen_count;
} CodexEdgeYSortContext;

typedef struct CodexAxisPickContext
{
    ProSolid solid;
    int best_axis_id;
    double best_score;
} CodexAxisPickContext;

typedef struct CodexCylinderSurfacePickContext
{
    ProSolid solid;
    int best_surface_id;
    double best_score;
    double best_radius;
    Pro3dPnt best_origin;
    ProVector best_axis_dir;
} CodexCylinderSurfacePickContext;

typedef struct CodexAxisMatchContext
{
    ProSolid solid;
    Pro3dPnt target_origin;
    ProVector target_axis_dir;
    int best_axis_id;
    double best_score;
} CodexAxisMatchContext;

typedef struct CodexRoundRuleCandidate
{
    ProSelection selection;
    int edge_id;
    ProEnttype curve_type;
    double center_x;
    double center_y;
    double center_z;
    double radius;
} CodexRoundRuleCandidate;

typedef struct CodexRoundRuleCollectContext
{
    ProSolid solid;
    ProSurface surface;
    CodexRoundRuleCandidate candidates[1024];
    int candidate_count;
    int seen_ids[2048];
    int seen_count;
} CodexRoundRuleCollectContext;

static char g_round_role_hint[16] = "";
static int g_round_used_edge_ids[16];
static int g_round_used_edge_count = 0;
static CodexRoundRuleCandidate g_round_used_curves[16];
static int g_round_used_curve_count = 0;
static double g_round_primary_plane_y = 0.0;
static int g_round_primary_plane_y_valid = 0;
static double g_round_primary_detected_plane_y = 0.0;
static int g_round_primary_detected_plane_y_valid = 0;
static double g_round_primary_center_x = 0.0;
static double g_round_primary_center_y = 0.0;
static double g_round_primary_center_z = 0.0;
static double g_round_primary_radius = 0.0;
static int g_round_primary_geom_valid = 0;
static CodexRoundRuleCandidate g_round_secondary_candidate;
static int g_round_secondary_geom_valid = 0;
static int g_round_candidate_dump_seq = 0;
static int g_round_plan_ready = 0;
static CodexRoundRuleCandidate g_round_plan_primary_sig;
static CodexRoundRuleCandidate g_round_plan_secondary_sig;
static CodexRoundRuleCandidate g_round_plan_tertiary_sig;
static int g_round_plan_primary_valid = 0;
static int g_round_plan_secondary_valid = 0;
static int g_round_plan_tertiary_valid = 0;
static CodexRoundRuleCandidate g_round_plan_candidates[1024];
static int g_round_plan_candidate_count = 0;
static CodexRoundRuleCandidate g_round_plan_targets[3];
static int g_round_plan_target_valid[3] = {0, 0, 0};

#define CODEX_ROUND_ROLE_PRIMARY 0
#define CODEX_ROUND_ROLE_SECONDARY 1
#define CODEX_ROUND_ROLE_TERTIARY 2

static int CodexRoundRoleToPlanIndex(const char *round_role)
{
    if (round_role == NULL || round_role[0] == '\0')
    {
        return -1;
    }
    if (strcmp(round_role, "primary") == 0) return CODEX_ROUND_ROLE_PRIMARY;
    if (strcmp(round_role, "secondary") == 0) return CODEX_ROUND_ROLE_SECONDARY;
    if (strcmp(round_role, "tertiary") == 0) return CODEX_ROUND_ROLE_TERTIARY;
    return -1;
}

static const CodexRoundRuleCandidate *CodexRoundGetPlannedTarget(const char *round_role)
{
    int idx = CodexRoundRoleToPlanIndex(round_role);
    if (idx < 0)
    {
        return NULL;
    }
    if (!g_round_plan_target_valid[idx])
    {
        return NULL;
    }
    return &g_round_plan_targets[idx];
}

static void CodexRoundDumpPlanTargets(void)
{
    FILE *file = fopen("D:\\PTC\\CodexToolkitBridge\\queue\\round_plan_targets_latest.txt", "w");
    if (file == NULL)
    {
        return;
    }
    fprintf(file, "plan_ready=%d\n", g_round_plan_ready);
    fprintf(
        file,
        "target[primary]=valid:%d;center:(%.6f,%.6f,%.6f);radius:%.6f;type:%d\n",
        g_round_plan_target_valid[CODEX_ROUND_ROLE_PRIMARY],
        g_round_plan_targets[CODEX_ROUND_ROLE_PRIMARY].center_x,
        g_round_plan_targets[CODEX_ROUND_ROLE_PRIMARY].center_y,
        g_round_plan_targets[CODEX_ROUND_ROLE_PRIMARY].center_z,
        g_round_plan_targets[CODEX_ROUND_ROLE_PRIMARY].radius,
        (int)g_round_plan_targets[CODEX_ROUND_ROLE_PRIMARY].curve_type);
    fprintf(
        file,
        "target[secondary]=valid:%d;center:(%.6f,%.6f,%.6f);radius:%.6f;type:%d\n",
        g_round_plan_target_valid[CODEX_ROUND_ROLE_SECONDARY],
        g_round_plan_targets[CODEX_ROUND_ROLE_SECONDARY].center_x,
        g_round_plan_targets[CODEX_ROUND_ROLE_SECONDARY].center_y,
        g_round_plan_targets[CODEX_ROUND_ROLE_SECONDARY].center_z,
        g_round_plan_targets[CODEX_ROUND_ROLE_SECONDARY].radius,
        (int)g_round_plan_targets[CODEX_ROUND_ROLE_SECONDARY].curve_type);
    fprintf(
        file,
        "target[tertiary]=valid:%d;center:(%.6f,%.6f,%.6f);radius:%.6f;type:%d\n",
        g_round_plan_target_valid[CODEX_ROUND_ROLE_TERTIARY],
        g_round_plan_targets[CODEX_ROUND_ROLE_TERTIARY].center_x,
        g_round_plan_targets[CODEX_ROUND_ROLE_TERTIARY].center_y,
        g_round_plan_targets[CODEX_ROUND_ROLE_TERTIARY].center_z,
        g_round_plan_targets[CODEX_ROUND_ROLE_TERTIARY].radius,
        (int)g_round_plan_targets[CODEX_ROUND_ROLE_TERTIARY].curve_type);
    fclose(file);
}

static void CodexRoundDumpPlanCandidates(void)
{
    FILE *file = fopen("D:\\PTC\\CodexToolkitBridge\\queue\\round_plan_candidates_latest.txt", "w");
    int i;
    if (file == NULL)
    {
        return;
    }
    fprintf(file, "count=%d\n", g_round_plan_candidate_count);
    for (i = 0; i < g_round_plan_candidate_count; ++i)
    {
        fprintf(
            file,
            "plan_candidate[%d]=id:%d;type:%d;center:(%.6f,%.6f,%.6f);radius:%.6f;valid:%d\n",
            i,
            g_round_plan_candidates[i].edge_id,
            (int)g_round_plan_candidates[i].curve_type,
            g_round_plan_candidates[i].center_x,
            g_round_plan_candidates[i].center_y,
            g_round_plan_candidates[i].center_z,
            g_round_plan_candidates[i].radius,
            CodexRoundCandidateGeomValid(&g_round_plan_candidates[i]));
    }
    fclose(file);
}

static int CodexRoundEdgeIdAlreadyUsed(int edge_id)
{
    int i;
    for (i = 0; i < g_round_used_edge_count; ++i)
    {
        if (g_round_used_edge_ids[i] == edge_id)
        {
            return 1;
        }
    }
    return 0;
}

static int CodexRoundCurveAlreadyUsed(const CodexRoundRuleCandidate *candidate)
{
    int i;
    const double center_tol = 1.0e-3;
    const double radius_tol = 1.0e-4;
    if (candidate == NULL)
    {
        return 0;
    }
    for (i = 0; i < g_round_used_curve_count; ++i)
    {
        const CodexRoundRuleCandidate *used = &g_round_used_curves[i];
        if (!CodexRoundCandidateGeomValid(used)) continue;
        if (used->curve_type != candidate->curve_type) continue;
        if (fabs(used->radius - candidate->radius) > radius_tol) continue;
        if (fabs(used->center_x - candidate->center_x) > center_tol) continue;
        if (fabs(used->center_y - candidate->center_y) > center_tol) continue;
        if (fabs(used->center_z - candidate->center_z) > center_tol) continue;
        return 1;
    }
    return 0;
}

static int CodexRoundIsSameCircle(
    const CodexRoundRuleCandidate *a,
    const CodexRoundRuleCandidate *b)
{
    long ax;
    long ay;
    long az;
    long ar;
    long bx;
    long by;
    long bz;
    long br;
    if (a == NULL || b == NULL)
    {
        return 0;
    }
    if (!CodexRoundCandidateGeomValid(a) || !CodexRoundCandidateGeomValid(b))
    {
        return 0;
    }
    ax = (long)((a->center_x >= 0.0 ? a->center_x * 1000.0 + 0.5 : a->center_x * 1000.0 - 0.5));
    ay = (long)((a->center_y >= 0.0 ? a->center_y * 1000.0 + 0.5 : a->center_y * 1000.0 - 0.5));
    az = (long)((a->center_z >= 0.0 ? a->center_z * 1000.0 + 0.5 : a->center_z * 1000.0 - 0.5));
    ar = (long)((a->radius >= 0.0 ? a->radius * 1000.0 + 0.5 : a->radius * 1000.0 - 0.5));
    bx = (long)((b->center_x >= 0.0 ? b->center_x * 1000.0 + 0.5 : b->center_x * 1000.0 - 0.5));
    by = (long)((b->center_y >= 0.0 ? b->center_y * 1000.0 + 0.5 : b->center_y * 1000.0 - 0.5));
    bz = (long)((b->center_z >= 0.0 ? b->center_z * 1000.0 + 0.5 : b->center_z * 1000.0 - 0.5));
    br = (long)((b->radius >= 0.0 ? b->radius * 1000.0 + 0.5 : b->radius * 1000.0 - 0.5));
    if (ax != bx) return 0;
    if (ay != by) return 0;
    if (az != bz) return 0;
    if (ar != br) return 0;
    return 1;
}

static void CodexDumpRoundCandidateSetToFile(
    const char *round_role,
    const CodexRoundRuleCandidate sorted[],
    int sorted_count,
    double target_radius)
{
    char role[32] = "none";
    char path[320];
    char latest_path[320];
    FILE *file = NULL;
    int i;
    int seq = 0;

    if (sorted == NULL || sorted_count <= 0)
    {
        return;
    }

    if (round_role != NULL && round_role[0] != '\0')
    {
        strncpy(role, round_role, sizeof(role) - 1);
        role[sizeof(role) - 1] = '\0';
    }

    seq = ++g_round_candidate_dump_seq;
    snprintf(
        path,
        sizeof(path),
        "D:\\PTC\\CodexToolkitBridge\\queue\\round_candidates_%s_%03d.txt",
        role,
        seq);
    snprintf(
        latest_path,
        sizeof(latest_path),
        "D:\\PTC\\CodexToolkitBridge\\queue\\round_candidates_%s_latest.txt",
        role);

    file = fopen(path, "w");
    if (file == NULL)
    {
        return;
    }
    fprintf(file, "role=%s\n", role);
    fprintf(file, "seq=%d\n", seq);
    fprintf(file, "target_radius=%.6f\n", target_radius);
    fprintf(file, "count=%d\n", sorted_count);
    for (i = 0; i < sorted_count; ++i)
    {
        fprintf(
            file,
            "candidate[%d]=id:%d;type:%d;center:(%.6f,%.6f,%.6f);radius:%.6f;used_edge:%d;used_curve:%d;valid:%d\n",
            i,
            sorted[i].edge_id,
            (int)sorted[i].curve_type,
            sorted[i].center_x,
            sorted[i].center_y,
            sorted[i].center_z,
            sorted[i].radius,
            CodexRoundEdgeIdAlreadyUsed(sorted[i].edge_id),
            CodexRoundCurveAlreadyUsed(&sorted[i]),
            CodexRoundCandidateGeomValid(&sorted[i]));
    }
    fclose(file);

    file = fopen(latest_path, "w");
    if (file != NULL)
    {
        fprintf(file, "role=%s\n", role);
        fprintf(file, "seq=%d\n", seq);
        fprintf(file, "target_radius=%.6f\n", target_radius);
        fprintf(file, "count=%d\n", sorted_count);
        for (i = 0; i < sorted_count; ++i)
        {
            fprintf(
                file,
                "candidate[%d]=id:%d;type:%d;center:(%.6f,%.6f,%.6f);radius:%.6f;used_edge:%d;used_curve:%d;valid:%d\n",
                i,
                sorted[i].edge_id,
                (int)sorted[i].curve_type,
                sorted[i].center_x,
                sorted[i].center_y,
                sorted[i].center_z,
                sorted[i].radius,
                CodexRoundEdgeIdAlreadyUsed(sorted[i].edge_id),
                CodexRoundCurveAlreadyUsed(&sorted[i]),
                CodexRoundCandidateGeomValid(&sorted[i]));
        }
        fclose(file);
    }
}

static int CodexRoundUniqueCandidatesInPlace(
    CodexRoundRuleCandidate candidates[],
    int candidate_count)
{
    int i;
    int write_idx = 0;
    if (candidates == NULL || candidate_count <= 0)
    {
        return 0;
    }
    for (i = 0; i < candidate_count; ++i)
    {
        int k;
        int duplicated = 0;
        for (k = 0; k < write_idx; ++k)
        {
            if (CodexRoundIsSameCircle(&candidates[i], &candidates[k]))
            {
                duplicated = 1;
                break;
            }
        }
        if (duplicated)
        {
            if (candidates[i].selection != NULL)
            {
                ProSelectionFree(&candidates[i].selection);
            }
            continue;
        }
        if (write_idx != i)
        {
            candidates[write_idx] = candidates[i];
            candidates[i].selection = NULL;
        }
        write_idx++;
    }
    {
        char line[128];
        snprintf(
            line,
            sizeof(line),
            "round_dedup=before:%d;after:%d;removed:%d",
            candidate_count,
            write_idx,
            candidate_count - write_idx);
        CodexAppendDebugFile(line);
    }
    return write_idx;
}

static void CodexRoundRefreshUsedCurvesFromCandidates(
    const CodexRoundRuleCandidate candidates[],
    int candidate_count)
{
    int i;
    int j;
    int refreshed = 0;
    if (candidates == NULL || candidate_count <= 0)
    {
        g_round_used_curve_count = 0;
        return;
    }

    for (i = 0; i < g_round_used_edge_count && refreshed < (int)(sizeof(g_round_used_curves) / sizeof(g_round_used_curves[0])); ++i)
    {
        int edge_id = g_round_used_edge_ids[i];
        for (j = 0; j < candidate_count; ++j)
        {
            if (candidates[j].edge_id != edge_id)
            {
                continue;
            }
            g_round_used_curves[refreshed++] = candidates[j];
            break;
        }
    }
    g_round_used_curve_count = refreshed;
}

static int CodexRoundFindCandidateBySignature(
    const CodexRoundRuleCandidate candidates[],
    int candidate_count,
    const CodexRoundRuleCandidate *signature)
{
    int i;
    if (candidates == NULL || candidate_count <= 0 || signature == NULL)
    {
        return -1;
    }
    for (i = 0; i < candidate_count; ++i)
    {
        if (CodexRoundIsSameCircle(&candidates[i], signature))
        {
            return i;
        }
    }
    return -1;
}

static void CodexRoundStorePlanCandidates(
    const CodexRoundRuleCandidate candidates[],
    int candidate_count)
{
    int i;
    g_round_plan_candidate_count = 0;
    if (candidates == NULL || candidate_count <= 0)
    {
        return;
    }
    if (candidate_count > (int)(sizeof(g_round_plan_candidates) / sizeof(g_round_plan_candidates[0])))
    {
        candidate_count = (int)(sizeof(g_round_plan_candidates) / sizeof(g_round_plan_candidates[0]));
    }
    for (i = 0; i < candidate_count; ++i)
    {
        g_round_plan_candidates[i] = candidates[i];
        g_round_plan_candidates[i].selection = NULL;
        g_round_plan_candidate_count++;
    }
}

static int CodexRoundCandidateIsQuantizedYZero(const CodexRoundRuleCandidate *candidate)
{
    long qy;
    if (candidate == NULL || !CodexRoundCandidateGeomValid(candidate))
    {
        return 0;
    }
    qy = (long)((candidate->center_y >= 0.0) ? (candidate->center_y * 1000.0 + 0.5) : (candidate->center_y * 1000.0 - 0.5));
    return qy == 0;
}

static void CodexRoundBuildPlannedEdgeIds(
    const CodexRoundRuleCandidate ignored_candidates[],
    int ignored_count)
{
    int i;
    int primary_idx = -1;
    int secondary_idx = -1;
    int tertiary_idx = -1;
    long best_primary_r_q = 0x7fffffffL;
    long best_secondary_r_q = -1;
    long best_tertiary_y_q = -0x7fffffffL;
    g_round_plan_ready = 0;
    g_round_plan_primary_valid = 0;
    g_round_plan_secondary_valid = 0;
    g_round_plan_tertiary_valid = 0;
    memset(g_round_plan_targets, 0, sizeof(g_round_plan_targets));
    memset(g_round_plan_target_valid, 0, sizeof(g_round_plan_target_valid));
    memset(&g_round_plan_primary_sig, 0, sizeof(g_round_plan_primary_sig));
    memset(&g_round_plan_secondary_sig, 0, sizeof(g_round_plan_secondary_sig));
    memset(&g_round_plan_tertiary_sig, 0, sizeof(g_round_plan_tertiary_sig));

    (void)ignored_candidates;
    (void)ignored_count;

    if (g_round_plan_candidate_count <= 0)
    {
        return;
    }

    CodexRoundDumpPlanCandidates();

    /* 1) Primary: y=0 plane, minimum radius. */
    for (i = 0; i < g_round_plan_candidate_count; ++i)
    {
        long radius_q;
        if (!CodexRoundCandidateIsQuantizedYZero(&g_round_plan_candidates[i])) continue;
        radius_q = (long)((g_round_plan_candidates[i].radius >= 0.0) ? (g_round_plan_candidates[i].radius * 1000.0 + 0.5) : (g_round_plan_candidates[i].radius * 1000.0 - 0.5));
        if (radius_q < best_primary_r_q)
        {
            best_primary_r_q = radius_q;
            primary_idx = i;
        }
    }
    if (primary_idx < 0)
    {
        for (i = 0; i < g_round_plan_candidate_count; ++i)
        {
            long radius_q;
            if (!CodexRoundCandidateGeomValid(&g_round_plan_candidates[i])) continue;
            radius_q = (long)((g_round_plan_candidates[i].radius >= 0.0) ? (g_round_plan_candidates[i].radius * 1000.0 + 0.5) : (g_round_plan_candidates[i].radius * 1000.0 - 0.5));
            if (radius_q < best_primary_r_q)
            {
                best_primary_r_q = radius_q;
                primary_idx = i;
            }
        }
    }

    if (primary_idx >= 0)
    {
        g_round_plan_primary_sig = g_round_plan_candidates[primary_idx];
        g_round_plan_targets[CODEX_ROUND_ROLE_PRIMARY] = g_round_plan_candidates[primary_idx];
        g_round_plan_target_valid[CODEX_ROUND_ROLE_PRIMARY] = 1;
        g_round_plan_primary_valid = 1;
    }

    /* 2) Secondary: y=0 plane, maximum radius. */
    for (i = 0; i < g_round_plan_candidate_count; ++i)
    {
        long radius_q;
        if (!CodexRoundCandidateIsQuantizedYZero(&g_round_plan_candidates[i])) continue;
        radius_q = (long)((g_round_plan_candidates[i].radius >= 0.0) ? (g_round_plan_candidates[i].radius * 1000.0 + 0.5) : (g_round_plan_candidates[i].radius * 1000.0 - 0.5));
        if (radius_q > best_secondary_r_q)
        {
            best_secondary_r_q = radius_q;
            secondary_idx = i;
        }
    }
    if (secondary_idx >= 0)
    {
        g_round_plan_secondary_sig = g_round_plan_candidates[secondary_idx];
        g_round_plan_targets[CODEX_ROUND_ROLE_SECONDARY] = g_round_plan_candidates[secondary_idx];
        g_round_plan_target_valid[CODEX_ROUND_ROLE_SECONDARY] = 1;
        g_round_plan_secondary_valid = 1;
    }

    /* 3) Tertiary: maximum y. */
    for (i = 0; i < g_round_plan_candidate_count; ++i)
    {
        long y_q;
        if (!CodexRoundCandidateGeomValid(&g_round_plan_candidates[i])) continue;
        y_q = (long)((g_round_plan_candidates[i].center_y >= 0.0) ? (g_round_plan_candidates[i].center_y * 1000.0 + 0.5) : (g_round_plan_candidates[i].center_y * 1000.0 - 0.5));
        if (y_q > best_tertiary_y_q)
        {
            best_tertiary_y_q = y_q;
            tertiary_idx = i;
        }
    }
    if (tertiary_idx >= 0)
    {
        g_round_plan_tertiary_sig = g_round_plan_candidates[tertiary_idx];
        g_round_plan_targets[CODEX_ROUND_ROLE_TERTIARY] = g_round_plan_candidates[tertiary_idx];
        g_round_plan_target_valid[CODEX_ROUND_ROLE_TERTIARY] = 1;
        g_round_plan_tertiary_valid = 1;
    }

    if (g_round_plan_primary_valid)
    {
        g_round_plan_ready = 1;
        CodexRoundDumpPlanTargets();
        {
            char line[256];
            snprintf(
                line,
                sizeof(line),
                "round_plan_ready=1;primary_sig:(%.6f,%.6f,%.6f,r=%.6f);secondary_sig:(%.6f,%.6f,%.6f,r=%.6f);tertiary_sig:(%.6f,%.6f,%.6f,r=%.6f)",
                g_round_plan_primary_sig.center_x,
                g_round_plan_primary_sig.center_y,
                g_round_plan_primary_sig.center_z,
                g_round_plan_primary_sig.radius,
                g_round_plan_secondary_sig.center_x,
                g_round_plan_secondary_sig.center_y,
                g_round_plan_secondary_sig.center_z,
                g_round_plan_secondary_sig.radius,
                g_round_plan_tertiary_sig.center_x,
                g_round_plan_tertiary_sig.center_y,
                g_round_plan_tertiary_sig.center_z,
                g_round_plan_tertiary_sig.radius);
            CodexAppendDebugFile(line);
        }
        {
            char idx_line[160];
            snprintf(
                idx_line,
                sizeof(idx_line),
                "round_plan_indices=primary:%d;secondary:%d;tertiary:%d;candidate_count:%d",
                primary_idx,
                secondary_idx,
                tertiary_idx,
                g_round_plan_candidate_count);
            CodexAppendDebugFile(idx_line);
        }
    }
}

static void CodexRoundRememberSelectedCandidate(const CodexRoundRuleCandidate *candidate, const char *round_role)
{
    if (candidate == NULL)
    {
        return;
    }
    if (g_round_used_edge_count < (int)(sizeof(g_round_used_edge_ids) / sizeof(g_round_used_edge_ids[0])))
    {
        g_round_used_edge_ids[g_round_used_edge_count++] = candidate->edge_id;
    }
    if (g_round_used_curve_count < (int)(sizeof(g_round_used_curves) / sizeof(g_round_used_curves[0])))
    {
        g_round_used_curves[g_round_used_curve_count++] = *candidate;
    }
    if (round_role != NULL && strcmp(round_role, "primary") == 0)
    {
        g_round_primary_plane_y = candidate->center_y;
        g_round_primary_plane_y_valid = 1;
        g_round_primary_detected_plane_y = candidate->center_y;
        g_round_primary_detected_plane_y_valid = 1;
        g_round_primary_center_x = candidate->center_x;
        g_round_primary_center_y = candidate->center_y;
        g_round_primary_center_z = candidate->center_z;
        g_round_primary_radius = candidate->radius;
        g_round_primary_geom_valid = 1;
        g_round_secondary_geom_valid = 0;
    }
    else if (round_role != NULL && strcmp(round_role, "secondary") == 0)
    {
        g_round_secondary_candidate = *candidate;
        g_round_secondary_geom_valid = 1;
    }
}

static void CodexSetRoundRoleHint(const char *role)
{
    if (role == NULL || role[0] == '\0')
    {
        g_round_role_hint[0] = '\0';
        return;
    }
    if (strcmp(role, "primary") == 0)
    {
        g_round_used_edge_count = 0;
        g_round_used_curve_count = 0;
        g_round_primary_plane_y = 0.0;
        g_round_primary_plane_y_valid = 0;
        g_round_primary_detected_plane_y = 0.0;
        g_round_primary_detected_plane_y_valid = 0;
        g_round_primary_center_x = 0.0;
        g_round_primary_center_y = 0.0;
        g_round_primary_center_z = 0.0;
        g_round_primary_radius = 0.0;
        g_round_primary_geom_valid = 0;
        g_round_secondary_geom_valid = 0;
        g_round_plan_ready = 0;
        g_round_plan_primary_valid = 0;
        g_round_plan_secondary_valid = 0;
        g_round_plan_tertiary_valid = 0;
        g_round_plan_candidate_count = 0;
        memset(g_round_plan_targets, 0, sizeof(g_round_plan_targets));
        memset(g_round_plan_target_valid, 0, sizeof(g_round_plan_target_valid));
    }
    strncpy(g_round_role_hint, role, sizeof(g_round_role_hint) - 1);
    g_round_role_hint[sizeof(g_round_role_hint) - 1] = '\0';
}

static int CodexRoundCandidateGeomValid(const CodexRoundRuleCandidate *candidate);

static ProError CodexVisitPlaneSurfaceCollectEdges(
    ProSurface surface,
    ProError status,
    ProAppData app_data);
static void CodexFreeEdgeReferenceContext(CodexEdgeReferenceContext *context);

typedef struct CodexProjectionSurfaceContext
{
    ProSolid solid;
    ProSelection surface_selection;
    ProSelection edge_refs[2];
    int found;
} CodexProjectionSurfaceContext;

typedef struct CodexLargestPlaneSurfaceContext
{
    ProSolid solid;
    ProSelection surface_selection;
    ProSelection edge_refs[2];
    double best_score;
    int found;
} CodexLargestPlaneSurfaceContext;

typedef struct CodexPlaneCountContext
{
    int plane_count;
} CodexPlaneCountContext;

typedef struct CodexSolidGeoReport
{
    int default_plane_pair_found;
    int outline_found;
    double outline_min[3];
    double outline_max[3];
    double overall_size[3];
    int planar_surface_count;
    int largest_plane_found;
    double largest_plane_score;
    int largest_plane_edge_pair_found;
    double largest_plane_edge_len_1;
    double largest_plane_edge_len_2;
    int projection_surface_found;
    int projection_global_pair_found;
    int projection_global_edge_pool_count;
    int datum_projection_pair_found;
    char primary_placement_face_role[64];
    double primary_placement_face_score;
    double primary_placement_face_confidence;
    char primary_placement_face_evidence[160];
    char orientation_reference_role[64];
    double orientation_reference_confidence;
    char orientation_reference_evidence[160];
    int target_point_ready;
    double target_point[3];
    char target_point_role[64];
    double target_point_confidence;
    char target_point_evidence[160];
    int modeling_feature_count;
    int protrusion_feature_count;
    int hole_feature_count;
    int round_feature_count;
    int chamfer_feature_count;
    int cut_feature_count;
    int curve_feature_count;
    int sketch_feature_count;
    int sketch_closed_loop_feature_count;
    int sketch_setup_plane_feature_count;
    int sketch_total_entity_count;
    int dimension_observed_count;
    int base_dims_count;
    double base_dims[3];
    int cut_dims_count;
    double cut_dims[3];
    int hole_dims_count;
    double hole_dims[2];
    int round_dims_count;
    double round_dims[2];
    char inferred_modeling_method[160];
    char inferred_feature_chain[1024];
    char feature_parameter_chain[4096];
} CodexSolidGeoReport;

typedef struct CodexDetailedFeatureDumpContext
{
    FILE *file;
    const char *detail_dir;
    int feature_index;
} CodexDetailedFeatureDumpContext;

static const char *CodexModelitemTypeLabel(ProType type)
{
    switch (type)
    {
    case PRO_FEATURE:
        return "feature";
    case PRO_SURFACE:
        return "surface";
    case PRO_EDGE:
        return "edge";
    case PRO_AXIS:
        return "axis";
    case PRO_CSYS:
        return "csys";
    case PRO_BODY:
        return "body";
    case PRO_CURVE:
        return "curve";
    case PRO_POINT:
        return "point";
    case PRO_QUILT:
        return "quilt";
    default:
        return "other";
    }
}

static const char *CodexFeatureStatusLabel(ProFeatStatus status)
{
    switch (status)
    {
    case PRO_FEAT_INVALID:
        return "invalid";
    case PRO_FEAT_ACTIVE:
        return "active";
    case PRO_FEAT_INACTIVE:
        return "inactive";
    case PRO_FEAT_FAMTAB_SUPPRESSED:
        return "family_table_suppressed";
    case PRO_FEAT_SIMP_REP_SUPPRESSED:
        return "simplified_rep_suppressed";
    case PRO_FEAT_PROG_SUPPRESSED:
        return "program_suppressed";
    case PRO_FEAT_SUPPRESSED:
        return "suppressed";
    case PRO_FEAT_UNREGENERATED:
        return "unregenerated";
    default:
        return "other";
    }
}

static const char *CodexSectionEntityTypeLabel(int type)
{
    switch (type)
    {
    case PRO_2D_POINT:
        return "point";
    case PRO_2D_LINE:
        return "line";
    case PRO_2D_CENTER_LINE:
        return "centerline";
    case PRO_2D_ARC:
        return "arc";
    case PRO_2D_CIRCLE:
        return "circle";
    case PRO_2D_COORD_SYS:
        return "coord_sys";
    case PRO_2D_POLYLINE:
        return "polyline";
    case PRO_2D_SPLINE:
        return "spline";
    case PRO_2D_TEXT:
        return "text";
    case PRO_2D_CONSTR_CIRCLE:
        return "construction_circle";
    case PRO_2D_BLEND_VERTEX:
        return "blend_vertex";
    case PRO_2D_ELLIPSE:
        return "ellipse";
    case PRO_2D_CONIC:
        return "conic";
    case PRO_2D_SEC_GROUP:
        return "section_group";
    case PRO_2D_B_SPLINE:
        return "b_spline";
    case PRO_2D_COMPOSITE_CURVE:
        return "composite_curve";
    default:
        return "unknown";
    }
}

static void CodexEnsureDirectoryExists(const char *path)
{
    DWORD attrs;

    if (path == NULL || path[0] == '\0')
    {
        return;
    }

    attrs = GetFileAttributesA(path);
    if (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0)
    {
        return;
    }

    CreateDirectoryA(path, NULL);
}

static void CodexWriteNormalizedText(FILE *file, const char *text)
{
    const char *cursor = text;

    if (file == NULL)
    {
        return;
    }

    if (text == NULL || text[0] == '\0')
    {
        fputs("(none)", file);
        return;
    }

    while (*cursor != '\0')
    {
        char ch = *cursor++;
        if (ch == '\r' || ch == '\n' || ch == '\t')
        {
            ch = ' ';
        }
        fputc(ch, file);
    }
}

static void CodexWriteSelectionModelitemSummary(FILE *file, ProSelection selection)
{
    ProError status;
    ProModelitem model_item;
    ProMdl owner = NULL;
    ProFeature owner_feature;
    ProError owner_feature_status;
    ProName item_name;
    ProName owner_name;
    char item_name_a[PRO_NAME_SIZE] = "";
    char owner_name_a[PRO_NAME_SIZE] = "";

    if (file == NULL)
    {
        return;
    }

    if (selection == NULL)
    {
        fputs("(none)", file);
        return;
    }

    memset(&model_item, 0, sizeof(model_item));
    memset(&owner_feature, 0, sizeof(owner_feature));
    memset(item_name, 0, sizeof(item_name));
    memset(owner_name, 0, sizeof(owner_name));

    status = ProSelectionModelitemGet(selection, &model_item);
    if (status != PRO_TK_NO_ERROR)
    {
        fprintf(file, "selection_error:%d", status);
        return;
    }

    if (ProModelitemNameGet(&model_item, item_name) == PRO_TK_NO_ERROR)
    {
        ProWstringToString(item_name_a, item_name);
    }
    if (ProModelitemMdlGet(&model_item, &owner) == PRO_TK_NO_ERROR &&
        ProMdlNameGet(owner, owner_name) == PRO_TK_NO_ERROR)
    {
        ProWstringToString(owner_name_a, owner_name);
    }

    owner_feature_status = ProGeomitemFeatureGet((ProGeomitem *)&model_item, &owner_feature);

    fprintf(
        file,
        "id:%d;type:%d;type_label:%s;name:%s;owner:%s",
        model_item.id,
        model_item.type,
        CodexModelitemTypeLabel(model_item.type),
        item_name_a[0] != '\0' ? item_name_a : "(unnamed)",
        owner_name_a[0] != '\0' ? owner_name_a : "(unknown)");

    fprintf(file, ";owner_feature_status:%d", owner_feature_status);
    if (owner_feature_status == PRO_TK_NO_ERROR)
    {
        ProFeattype feature_type = (ProFeattype)0;
        fprintf(file, ";owner_feature_id:%d", owner_feature.id);
        if (ProFeatureTypeGet(&owner_feature, &feature_type) == PRO_TK_NO_ERROR)
        {
            fprintf(file, ";owner_feature_type:%d", (int)feature_type);
        }
    }

    if (model_item.type == PRO_SURFACE)
    {
        ProSurface surface = NULL;
        ProSrftype surface_type = (ProSrftype)0;
        if (ProGeomitemToSurface((ProGeomitem *)&model_item, &surface) == PRO_TK_NO_ERROR &&
            ProSurfaceTypeGet(surface, &surface_type) == PRO_TK_NO_ERROR)
        {
            fprintf(file, ";surface_type:%d", (int)surface_type);
        }
    }
}

static void CodexWriteDimensionList(FILE *file, ProFeature *feature)
{
    CodexDimensionCollectContext dim_context;
    ProError status;

    if (file == NULL || feature == NULL)
    {
        return;
    }

    memset(&dim_context, 0, sizeof(dim_context));
    status = ProFeatureDimensionVisit(feature, CodexVisitFeatureDimension, NULL, &dim_context);
    if (status == PRO_TK_NO_ERROR || status == PRO_TK_E_NOT_FOUND)
    {
        CodexWriteNormalizedText(file, dim_context.buffer);
    }
    else
    {
        fprintf(file, "dimension_visit_error:%d", status);
    }
}

static void CodexWriteFeatureTreeXmlFile(
    ProFeature *feature,
    const char *detail_dir,
    int feature_number,
    int *status_out,
    char *path_out,
    size_t path_out_size)
{
    ProError status;
    ProElement tree = NULL;
    char path_a[512];
    wchar_t path_w[512];

    if (path_out != NULL && path_out_size > 0)
    {
        path_out[0] = '\0';
    }
    if (status_out != NULL)
    {
        *status_out = PRO_TK_GENERAL_ERROR;
    }

    if (feature == NULL || detail_dir == NULL || detail_dir[0] == '\0')
    {
        return;
    }

    snprintf(path_a, sizeof(path_a), "%s\\feature_%03d_tree.xml", detail_dir, feature_number);
    if (MultiByteToWideChar(CP_UTF8, 0, path_a, -1, path_w, (int)(sizeof(path_w) / sizeof(path_w[0]))) <= 0)
    {
        return;
    }

    status = ProFeatureElemtreeExtract(feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &tree);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProElemtreeWrite(tree, PRO_ELEMTREE_XML, path_w);
    }

    if (tree != NULL)
    {
        ProElementFree(&tree);
    }

    if (status == PRO_TK_NO_ERROR && path_out != NULL && path_out_size > 0)
    {
        snprintf(path_out, path_out_size, "%s", path_a);
    }
    if (status_out != NULL)
    {
        *status_out = status;
    }
}

static void CodexWriteSectionEntityGeometry(FILE *file, Pro2dEntdef *entity)
{
    unsigned int i;

    if (file == NULL || entity == NULL)
    {
        return;
    }

    switch (entity->type)
    {
    case PRO_2D_POINT:
    case PRO_2D_COORD_SYS:
    {
        Pro2dPointdef *point = (Pro2dPointdef *)entity;
        fprintf(file, ";p=(%.6f,%.6f)", point->pnt[0], point->pnt[1]);
        break;
    }
    case PRO_2D_LINE:
    case PRO_2D_CENTER_LINE:
    {
        Pro2dLinedef *line = (Pro2dLinedef *)entity;
        fprintf(
            file,
            ";end1=(%.6f,%.6f);end2=(%.6f,%.6f)",
            line->end1[0], line->end1[1],
            line->end2[0], line->end2[1]);
        break;
    }
    case PRO_2D_ARC:
    {
        Pro2dArcdef *arc = (Pro2dArcdef *)entity;
        fprintf(
            file,
            ";center=(%.6f,%.6f);radius=%.6f;start=%.6f;end=%.6f",
            arc->center[0], arc->center[1],
            arc->radius,
            arc->start_angle,
            arc->end_angle);
        break;
    }
    case PRO_2D_CIRCLE:
    case PRO_2D_CONSTR_CIRCLE:
    {
        Pro2dCircledef *circle = (Pro2dCircledef *)entity;
        fprintf(
            file,
            ";center=(%.6f,%.6f);radius=%.6f",
            circle->center[0], circle->center[1],
            circle->radius);
        break;
    }
    case PRO_2D_POLYLINE:
    {
        Pro2dPolylinedef *poly = (Pro2dPolylinedef *)entity;
        fprintf(file, ";points=%u", poly->n_points);
        if (poly->point_arr != NULL)
        {
            for (i = 0; i < poly->n_points; ++i)
            {
                fprintf(file, ";p%u=(%.6f,%.6f)", i + 1, poly->point_arr[i][0], poly->point_arr[i][1]);
            }
        }
        break;
    }
    case PRO_2D_SPLINE:
    {
        Pro2dSplinedef *spline = (Pro2dSplinedef *)entity;
        fprintf(file, ";points=%u;tangency=%d", spline->n_points, (int)spline->tangency_type);
        if (spline->point_arr != NULL)
        {
            for (i = 0; i < spline->n_points; ++i)
            {
                fprintf(file, ";p%u=(%.6f,%.6f)", i + 1, spline->point_arr[i][0], spline->point_arr[i][1]);
            }
        }
        break;
    }
    case PRO_2D_TEXT:
    {
        Pro2dTextdef *text = (Pro2dTextdef *)entity;
        fprintf(
            file,
            ";corner1=(%.6f,%.6f);corner2=(%.6f,%.6f)",
            text->first_corner[0], text->first_corner[1],
            text->second_corner[0], text->second_corner[1]);
        break;
    }
    case PRO_2D_BLEND_VERTEX:
    {
        Pro2dBlendVertexdef *blend = (Pro2dBlendVertexdef *)entity;
        fprintf(file, ";p=(%.6f,%.6f);depth=%d", blend->pnt[0], blend->pnt[1], blend->depth_level);
        break;
    }
    case PRO_2D_ELLIPSE:
    {
        Pro2dEllipsedef *ellipse = (Pro2dEllipsedef *)entity;
        fprintf(
            file,
            ";origin=(%.6f,%.6f);xr=%.6f;yr=%.6f",
            ellipse->origin[0], ellipse->origin[1],
            ellipse->x_radius,
            ellipse->y_radius);
        break;
    }
    case PRO_2D_CONIC:
    {
        Pro2dConicdef *conic = (Pro2dConicdef *)entity;
        fprintf(
            file,
            ";p1=(%.6f,%.6f);p2=(%.6f,%.6f);shoulder=(%.6f,%.6f);param=%.6f",
            conic->first_end_point[0], conic->first_end_point[1],
            conic->second_end_point[0], conic->second_end_point[1],
            conic->shoulder_point[0], conic->shoulder_point[1],
            conic->parameter);
        break;
    }
    case PRO_2D_SEC_GROUP:
    {
        Pro2dSecGroupdef *group = (Pro2dSecGroupdef *)entity;
        fprintf(file, ";attach=(%.6f,%.6f)", group->att_point[0], group->att_point[1]);
        break;
    }
    case PRO_2D_B_SPLINE:
    {
        Pro2dBSplinedef *bspline = (Pro2dBSplinedef *)entity;
        fprintf(file, ";degree=%d;ctrl_points=%d;knots=%d", bspline->degree, bspline->num_c_points, bspline->num_knots);
        if (bspline->c_pnts != NULL)
        {
            for (i = 0; i < (unsigned int)bspline->num_c_points; ++i)
            {
                fprintf(file, ";cp%u=(%.6f,%.6f)", i + 1, bspline->c_pnts[i][0], bspline->c_pnts[i][1]);
            }
        }
        break;
    }
    case PRO_2D_COMPOSITE_CURVE:
    {
        Pro2dCompCurvedef *curve = (Pro2dCompCurvedef *)entity;
        fprintf(
            file,
            ";end1=(%.6f,%.6f);end2=(%.6f,%.6f)",
            curve->end1[0], curve->end1[1],
            curve->end2[0], curve->end2[1]);
        break;
    }
    default:
        break;
    }
}

static void CodexWriteFeatureSectionDetails(FILE *file, ProFeature *feature, int feature_index)
{
    ProError status;
    int section_count = 0;
    int section_index;

    if (file == NULL || feature == NULL)
    {
        return;
    }

    status = ProFeatureNumSectionsGet(feature, &section_count);
    if (status != PRO_TK_NO_ERROR)
    {
        fprintf(file, "feature.%d.section_count=0\n", feature_index);
        fprintf(file, "feature.%d.section_query_status=%d\n", feature_index, status);
        return;
    }

    fprintf(file, "feature.%d.section_count=%d\n", feature_index, section_count);
    for (section_index = 0; section_index < section_count; ++section_index)
    {
        ProSection section = NULL;
        int *entity_ids = NULL;
        int entity_count = 0;
        int entity_index;
        ProSectionShape shape = (ProSectionShape)0;

        status = ProFeatureSectionCopy(feature, section_index, &section);
        fprintf(file, "feature.%d.section.%d.copy_status=%d\n", feature_index, section_index + 1, status);
        if (status != PRO_TK_NO_ERROR || section == NULL)
        {
            continue;
        }

        if (ProSectionShapeGet(section, &shape) == PRO_TK_NO_ERROR)
        {
            fprintf(file, "feature.%d.section.%d.shape=%d\n", feature_index, section_index + 1, (int)shape);
        }
        else
        {
            fprintf(file, "feature.%d.section.%d.shape_status=%d\n", feature_index, section_index + 1, PRO_TK_GENERAL_ERROR);
        }

        status = ProSectionEntityIdsGet(section, &entity_ids, &entity_count);
        fprintf(file, "feature.%d.section.%d.entity_count=%d\n", feature_index, section_index + 1, status == PRO_TK_NO_ERROR ? entity_count : 0);
        if (status == PRO_TK_NO_ERROR && entity_ids != NULL)
        {
            for (entity_index = 0; entity_index < entity_count; ++entity_index)
            {
                Pro2dEntdef *entity = NULL;
                ProBoolean is_projection = PRO_B_FALSE;
                ProBoolean is_construction = PRO_B_FALSE;
                ProSelection reference_selection = NULL;
                ProError entity_status;
                ProError projection_status;
                ProError construction_status;
                ProError reference_status;

                entity_status = ProSectionEntityGet(section, entity_ids[entity_index], &entity);
                fprintf(
                    file,
                    "feature.%d.section.%d.entity.%d=id:%d;type:%d;type_label:%s;entity_status:%d",
                    feature_index,
                    section_index + 1,
                    entity_index + 1,
                    entity_ids[entity_index],
                    entity != NULL ? entity->type : -1,
                    CodexSectionEntityTypeLabel(entity != NULL ? entity->type : -1),
                    entity_status);

                if (entity_status == PRO_TK_NO_ERROR && entity != NULL)
                {
                    CodexWriteSectionEntityGeometry(file, entity);
                }

                projection_status = ProSectionEntityIsProjection(section, entity_ids[entity_index], &is_projection);
                fprintf(file, ";projection_status:%d", projection_status);
                if (projection_status == PRO_TK_NO_ERROR)
                {
                    fprintf(file, ";projection:%d", is_projection == PRO_B_TRUE ? 1 : 0);
                }

                construction_status = ProSectionEntityIsConstruction(section, entity_ids[entity_index], &is_construction);
                fprintf(file, ";construction_status:%d", construction_status);
                if (construction_status == PRO_TK_NO_ERROR)
                {
                    fprintf(file, ";construction:%d", is_construction == PRO_B_TRUE ? 1 : 0);
                }

                reference_status = ProSectionEntityReferenceGet(section, entity_ids[entity_index], &reference_selection);
                fprintf(file, ";reference_status:%d", reference_status);
                if (reference_status == PRO_TK_NO_ERROR && reference_selection != NULL)
                {
                    fputs(";reference:", file);
                    CodexWriteSelectionModelitemSummary(file, reference_selection);
                    ProSelectionFree(&reference_selection);
                }

                fputc('\n', file);
            }
        }

        if (entity_ids != NULL)
        {
            ProArrayFree((ProArray *)&entity_ids);
        }
        ProSectionFree(&section);
    }
}

static ProError CodexVisitDetailedFeatureDump(
    ProFeature *feature,
    ProError status,
    ProAppData app_data)
{
    CodexDetailedFeatureDumpContext *context = (CodexDetailedFeatureDumpContext *)app_data;
    ProBoolean visible = PRO_B_FALSE;
    ProFeatStatus feature_status;
    ProFeattype feature_type;
    ProName feature_name_w;
    char feature_name_a[PRO_NAME_SIZE] = "";
    char parameter_token[256] = "";
    char tree_path[512] = "";
    int feature_number = -1;
    int tree_status = PRO_TK_GENERAL_ERROR;
    int dimension_count = 0;
    int dimension_values_count = 0;
    double dimension_values[8];

    if (status != PRO_TK_NO_ERROR || context == NULL || context->file == NULL || feature == NULL)
    {
        return PRO_TK_NO_ERROR;
    }

    if (ProFeatureVisibilityGet(feature, &visible) != PRO_TK_NO_ERROR || visible != PRO_B_TRUE)
    {
        return PRO_TK_NO_ERROR;
    }

    if (ProFeatureStatusGet(feature, &feature_status) != PRO_TK_NO_ERROR)
    {
        feature_status = PRO_FEAT_INVALID;
    }
    if (feature_status == PRO_FEAT_SUPPRESSED ||
        feature_status == PRO_FEAT_FAMTAB_SUPPRESSED ||
        feature_status == PRO_FEAT_SIMP_REP_SUPPRESSED ||
        feature_status == PRO_FEAT_PROG_SUPPRESSED)
    {
        return PRO_TK_NO_ERROR;
    }

    if (ProFeatureTypeGet(feature, &feature_type) != PRO_TK_NO_ERROR)
    {
        return PRO_TK_NO_ERROR;
    }

    memset(feature_name_w, 0, sizeof(feature_name_w));
    if (ProFeatureNumberGet(feature, &feature_number) != PRO_TK_NO_ERROR)
    {
        feature_number = context->feature_index + 1;
    }

    if (ProModelitemNameGet((ProModelitem *)feature, feature_name_w) == PRO_TK_NO_ERROR)
    {
        ProWstringToString(feature_name_a, feature_name_w);
    }

    memset(dimension_values, 0, sizeof(dimension_values));
    (void)CodexCollectFeatureParameterSnapshot(
        feature,
        parameter_token,
        sizeof(parameter_token),
        &dimension_count,
        dimension_values,
        (int)(sizeof(dimension_values) / sizeof(dimension_values[0])),
        &dimension_values_count);

    context->feature_index++;

    fprintf(context->file, "feature.%d.number=%d\n", context->feature_index, feature_number);
    fprintf(context->file, "feature.%d.type=%s\n", context->feature_index, CodexFeatureTypeLabel(feature_type));
    fprintf(context->file, "feature.%d.type_id=%d\n", context->feature_index, (int)feature_type);
    fprintf(context->file, "feature.%d.visible=%d\n", context->feature_index, visible == PRO_B_TRUE ? 1 : 0);
    fprintf(context->file, "feature.%d.status=%s\n", context->feature_index, CodexFeatureStatusLabel(feature_status));
    fprintf(context->file, "feature.%d.status_id=%d\n", context->feature_index, (int)feature_status);
    fprintf(context->file, "feature.%d.name=", context->feature_index);
    CodexWriteNormalizedText(context->file, feature_name_a);
    fputc('\n', context->file);
    fprintf(context->file, "feature.%d.parameter_snapshot=", context->feature_index);
    CodexWriteNormalizedText(context->file, parameter_token);
    fputc('\n', context->file);
    fprintf(context->file, "feature.%d.dimensions=", context->feature_index);
    CodexWriteDimensionList(context->file, feature);
    fputc('\n', context->file);

    CodexWriteFeatureTreeXmlFile(feature, context->detail_dir, feature_number, &tree_status, tree_path, sizeof(tree_path));
    fprintf(context->file, "feature.%d.raw_tree_xml=", context->feature_index);
    CodexWriteNormalizedText(context->file, tree_path);
    fputc('\n', context->file);
    fprintf(context->file, "feature.%d.raw_tree_xml_status=%d\n", context->feature_index, tree_status);

    CodexWriteFeatureSectionDetails(context->file, feature, context->feature_index);
    fputc('\n', context->file);
    return PRO_TK_NO_ERROR;
}

static void CodexWriteDetailedModelDump(
    ProSolid solid,
    const char *part_name,
    const CodexSolidGeoReport *report)
{
    FILE *file;
    CodexDetailedFeatureDumpContext context;
    ProError status;

    if (solid == NULL)
    {
        return;
    }

    CodexEnsureDirectoryExists(CODEX_MODEL_DETAIL_DIR);
    file = fopen(CODEX_MODEL_DETAIL_FILE, "w");
    if (file == NULL)
    {
        return;
    }

    memset(&context, 0, sizeof(context));
    context.file = file;
    context.detail_dir = CODEX_MODEL_DETAIL_DIR;

    fprintf(file, "mode=detailed_model_dump\n");
    fprintf(file, "part=%s\n", part_name != NULL ? part_name : "(unknown)");
    if (report != NULL)
    {
        fprintf(file, "summary.modeling_feature_count=%d\n", report->modeling_feature_count);
        fprintf(file, "summary.inferred_method=%s\n", report->inferred_modeling_method[0] != '\0' ? report->inferred_modeling_method : "(unknown)");
        fprintf(file, "summary.feature_chain=%s\n", report->inferred_feature_chain[0] != '\0' ? report->inferred_feature_chain : "(none)");
    }

    status = ProSolidFeatVisit(solid, CodexVisitDetailedFeatureDump, NULL, &context);
    fprintf(file, "feature_dump_status=%d\n", status == PRO_TK_E_NOT_FOUND ? PRO_TK_NO_ERROR : status);
    fprintf(file, "feature_count=%d\n", context.feature_index);
    fclose(file);
}

typedef struct CodexHelicalSweepDetailContext
{
    FILE *file;
    const char *detail_dir;
    int found;
} CodexHelicalSweepDetailContext;

static void CodexWriteFeatureTreeKeyNodes(
    FILE *file,
    const char *xml_path)
{
    static const char *keys[] =
    {
        "PRO_E_SWEEP_FRAME_COMP",
        "PRO_E_FRM_OPT_TRAJ",
        "PRO_E_OPT_TRAJ",
        "PRO_E_SWEEP_PROF_COMP",
        "PRO_E_SWEEP_SECTION",
        "PRO_E_STD_SEC_SETUP_PLANE",
        "PRO_E_STD_SEC_PLANE",
        "PRO_E_STD_SEC_PLANE_ORIENT_REF",
        "PRO_E_REVOLVE_AXIS",
        "PRO_E_REVOLVE_AXIS_OPT",
        "PRO_E_HLSWP",
        "PRO_XML_REFERENCE_ID",
        "PRO_XML_REFERENCE_TYPE"
    };
    FILE *xml;
    char line[1024];
    int match_index = 0;
    int i;

    if (file == NULL || xml_path == NULL || xml_path[0] == '\0')
    {
        return;
    }

    xml = fopen(xml_path, "r");
    if (xml == NULL)
    {
        fprintf(file, "tree_key_scan_status=open_failed\n");
        return;
    }

    while (fgets(line, sizeof(line), xml) != NULL)
    {
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
        {
            line[len - 1] = '\0';
            --len;
        }
        for (i = 0; i < (int)(sizeof(keys) / sizeof(keys[0])); ++i)
        {
            if (strstr(line, keys[i]) != NULL)
            {
                ++match_index;
                fprintf(file, "tree_key.%d=", match_index);
                CodexWriteNormalizedText(file, line);
                fputc('\n', file);
                break;
            }
        }
    }

    fclose(xml);
}

static void CodexWriteNamedDatumSurfaceMapping(
    FILE *file,
    ProSolid solid,
    const wchar_t *datum_name,
    const char *label)
{
    ProSelection selection = NULL;
    ProError status;
    ProModelitem model_item;

    if (file == NULL || solid == NULL || datum_name == NULL || label == NULL)
    {
        return;
    }

    memset(&model_item, 0, sizeof(model_item));
    status = CodexFindNamedSurfaceSelection(solid, datum_name, &selection);
    fprintf(file, "named_ref.%s.lookup_status=%d\n", label, status);
    if (status == PRO_TK_NO_ERROR && selection != NULL)
    {
        status = ProSelectionModelitemGet(selection, &model_item);
        fprintf(file, "named_ref.%s.modelitem_status=%d\n", label, status);
        if (status == PRO_TK_NO_ERROR)
        {
            fprintf(
                file,
                "named_ref.%s=id:%d;type:%d;type_label:%s\n",
                label,
                model_item.id,
                model_item.type,
                CodexModelitemTypeLabel(model_item.type));
        }
        ProSelectionFree(&selection);
    }
}

static ProError CodexVisitHelicalSweepDetail(
    ProFeature *feature,
    ProError status,
    ProAppData app_data)
{
    CodexHelicalSweepDetailContext *context = (CodexHelicalSweepDetailContext *)app_data;
    ProBoolean visible = PRO_B_FALSE;
    ProFeatStatus feature_status;
    ProFeattype feature_type;
    int section_count = 0;
    int feature_number = -1;
    char parameter_token[256] = "";
    char tree_path[512] = "";
    int tree_status = PRO_TK_GENERAL_ERROR;

    if (status != PRO_TK_NO_ERROR || context == NULL || context->file == NULL || feature == NULL || context->found)
    {
        return PRO_TK_NO_ERROR;
    }

    if (ProFeatureVisibilityGet(feature, &visible) != PRO_TK_NO_ERROR || visible != PRO_B_TRUE)
    {
        return PRO_TK_NO_ERROR;
    }
    if (ProFeatureStatusGet(feature, &feature_status) != PRO_TK_NO_ERROR)
    {
        return PRO_TK_NO_ERROR;
    }
    if (feature_status == PRO_FEAT_SUPPRESSED ||
        feature_status == PRO_FEAT_FAMTAB_SUPPRESSED ||
        feature_status == PRO_FEAT_SIMP_REP_SUPPRESSED ||
        feature_status == PRO_FEAT_PROG_SUPPRESSED)
    {
        return PRO_TK_NO_ERROR;
    }
    if (ProFeatureTypeGet(feature, &feature_type) != PRO_TK_NO_ERROR || feature_type != PRO_FEAT_CUT)
    {
        return PRO_TK_NO_ERROR;
    }
    if (ProFeatureNumSectionsGet(feature, &section_count) != PRO_TK_NO_ERROR || section_count < 2)
    {
        return PRO_TK_NO_ERROR;
    }

    (void)ProFeatureNumberGet(feature, &feature_number);
    (void)CodexCollectFeatureParameterSnapshot(
        feature,
        parameter_token,
        sizeof(parameter_token),
        NULL,
        NULL,
        0,
        NULL);
    CodexWriteFeatureTreeXmlFile(feature, context->detail_dir, feature_number, &tree_status, tree_path, sizeof(tree_path));

    fprintf(context->file, "mode=helical_sweep_detail\n");
    fprintf(context->file, "target_feature.number=%d\n", feature_number);
    fprintf(context->file, "target_feature.type=%s\n", CodexFeatureTypeLabel(feature_type));
    fprintf(context->file, "target_feature.parameter_snapshot=");
    CodexWriteNormalizedText(context->file, parameter_token);
    fputc('\n', context->file);
    fprintf(context->file, "target_feature.dimensions=");
    CodexWriteDimensionList(context->file, feature);
    fputc('\n', context->file);
    fprintf(context->file, "target_feature.section_count=%d\n", section_count);
    fprintf(context->file, "target_feature.raw_tree_xml=");
    CodexWriteNormalizedText(context->file, tree_path);
    fputc('\n', context->file);
    fprintf(context->file, "target_feature.raw_tree_xml_status=%d\n", tree_status);
    CodexWriteFeatureTreeKeyNodes(context->file, tree_path);
    CodexWriteFeatureSectionDetails(context->file, feature, 1);
    context->found = 1;
    return PRO_TK_NO_ERROR;
}

static ProError CodexWriteHelicalSweepDetailReport(
    ProSolid solid,
    const char *part_name)
{
    FILE *file;
    CodexHelicalSweepDetailContext context;
    ProError status;

    if (solid == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    file = fopen(CODEX_HELICAL_SWEEP_DETAIL_FILE, "w");
    if (file == NULL)
    {
        return PRO_TK_GENERAL_ERROR;
    }

    memset(&context, 0, sizeof(context));
    context.file = file;
    context.detail_dir = CODEX_MODEL_DETAIL_DIR;

    fprintf(file, "part=%s\n", part_name != NULL ? part_name : "(unknown)");
    CodexWriteNamedDatumSurfaceMapping(file, solid, L"RIGHT", "right_surface");
    CodexWriteNamedDatumSurfaceMapping(file, solid, L"TOP", "top_surface");
    CodexWriteNamedDatumSurfaceMapping(file, solid, L"FRONT", "front_surface");
    status = ProSolidFeatVisit(solid, CodexVisitHelicalSweepDetail, NULL, &context);
    if (status == PRO_TK_NO_ERROR && !context.found)
    {
        fprintf(file, "target_feature.status=not_found\n");
        status = PRO_TK_E_NOT_FOUND;
    }
    fclose(file);
    return status;
}

static ProError CodexVisitModelPlaneSurface(
    ProSurface surface,
    ProError status,
    ProAppData app_data)
{
    CodexPlaneScanContext *context = (CodexPlaneScanContext *)app_data;
    ProSrftype surface_type;
    ProModelitem surface_item;
    ProError local_status;
    char line[128];

    if (status != PRO_TK_NO_ERROR || context == NULL)
    {
        return status;
    }

    if (context->plane_count >= 2)
    {
        return PRO_TK_NO_ERROR;
    }

    local_status = ProSurfaceTypeGet(surface, &surface_type);
    if (local_status != PRO_TK_NO_ERROR)
    {
        return local_status;
    }

    if (surface_type != PRO_SRF_PLANE)
    {
        return PRO_TK_NO_ERROR;
    }

    local_status = ProSurfaceToGeomitem(context->solid, surface, &surface_item);
    if (local_status != PRO_TK_NO_ERROR)
    {
        return local_status;
    }

    local_status = ProSelectionAlloc(NULL, &surface_item, &context->plane_selections[context->plane_count]);
    if (local_status != PRO_TK_NO_ERROR)
    {
        return local_status;
    }

    context->plane_count++;
    snprintf(line, sizeof(line), "stage=face_scan_found_plane; count=%d", context->plane_count);
    CodexAppendDebugFile(line);
    return PRO_TK_NO_ERROR;
}

static ProError CodexVisitCountPlaneSurface(
    ProSurface surface,
    ProError status,
    ProAppData app_data)
{
    CodexPlaneCountContext *context = (CodexPlaneCountContext *)app_data;
    ProSrftype surface_type;

    if (status != PRO_TK_NO_ERROR || context == NULL)
    {
        return status;
    }

    status = ProSurfaceTypeGet(surface, &surface_type);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    if (surface_type == PRO_SRF_PLANE)
    {
        context->plane_count++;
    }

    return PRO_TK_NO_ERROR;
}

static ProError CodexFindModelPlaneSurfaceSelections(
    ProSolid solid,
    ProSelection *place_plane,
    ProSelection *orient_plane)
{
    ProError status;
    ProSolidBody *bodies = NULL;
    int body_count = 0;
    int body_index;
    CodexPlaneScanContext context;
    char line[160];

    memset(&context, 0, sizeof(context));
    context.solid = solid;

    CodexAppendDebugFile("stage=face_scan_begin");
    status = ProSolidBodiesCollect(solid, &bodies);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArraySizeGet((ProArray)bodies, &body_count);
    }

    if (status == PRO_TK_NO_ERROR)
    {
        for (body_index = 0; body_index < body_count && context.plane_count < 2; body_index++)
        {
            status = ProSolidBodySurfaceVisit(&bodies[body_index], CodexVisitModelPlaneSurface, &context);
            if (status != PRO_TK_NO_ERROR)
            {
                break;
            }
        }
    }

    if (status == PRO_TK_NO_ERROR && context.plane_count < 2)
    {
        status = PRO_TK_E_NOT_FOUND;
    }

    snprintf(
        line,
        sizeof(line),
        "stage=face_scan_done; count=%d; status=%d(%s)",
        context.plane_count,
        status,
        CodexErrorLabel(status));
    CodexAppendDebugFile(line);

    if (status == PRO_TK_NO_ERROR)
    {
        *place_plane = context.plane_selections[0];
        *orient_plane = context.plane_selections[1];
    }
    else
    {
        if (context.plane_selections[0] != NULL)
        {
            ProSelectionFree(&context.plane_selections[0]);
        }
        if (context.plane_selections[1] != NULL)
        {
            ProSelectionFree(&context.plane_selections[1]);
        }
    }

    if (bodies != NULL)
    {
        ProArrayFree((ProArray *)&bodies);
    }

    return status;
}

static ProError CodexVisitContourLineEdge(
    ProEdge edge,
    ProError status,
    ProAppData app_data)
{
    CodexEdgeReferenceContext *context = (CodexEdgeReferenceContext *)app_data;
    ProGeomitemdata *edge_data = NULL;
    ProCurvedata *curve_data = NULL;
    ProEnttype curve_type = PRO_ENT_NONE;
    Pro3dPnt end1;
    Pro3dPnt end2;
    ProGeomitem edge_item;
    ProSelection edge_sel = NULL;
    double dx;
    double dy;
    double dz;
    double length_sq;

    if (status != PRO_TK_NO_ERROR || context == NULL)
    {
        return status;
    }

    if (context->count >= 32)
    {
        return PRO_TK_NO_ERROR;
    }

    status = ProEdgeDataGet(edge, &edge_data);
    if (status != PRO_TK_NO_ERROR || edge_data == NULL)
    {
        return PRO_TK_NO_ERROR;
    }

    curve_data = PRO_CURVE_DATA(edge_data);
    if (curve_data == NULL)
    {
        ProGeomitemdataFree(&edge_data);
        return PRO_TK_NO_ERROR;
    }

    status = ProCurvedataTypeGet(curve_data, &curve_type);
    if (status != PRO_TK_NO_ERROR || curve_type != PRO_ENT_LINE)
    {
        ProGeomitemdataFree(&edge_data);
        return PRO_TK_NO_ERROR;
    }

    status = ProLinedataGet(curve_data, end1, end2);
    if (status != PRO_TK_NO_ERROR)
    {
        ProGeomitemdataFree(&edge_data);
        return PRO_TK_NO_ERROR;
    }

    dx = end2[0] - end1[0];
    dy = end2[1] - end1[1];
    dz = end2[2] - end1[2];
    length_sq = dx * dx + dy * dy + dz * dz;
    if (length_sq <= 1e-12)
    {
        ProGeomitemdataFree(&edge_data);
        return PRO_TK_NO_ERROR;
    }

    status = ProEdgeToGeomitem(context->solid, edge, &edge_item);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProSelectionAlloc(NULL, &edge_item, &edge_sel);
    }

    if (status == PRO_TK_NO_ERROR && edge_sel != NULL)
    {
        double inv_len = 1.0 / sqrt(length_sq);
        int idx = context->count;
        context->selections[idx] = edge_sel;
        context->directions[idx][0] = dx * inv_len;
        context->directions[idx][1] = dy * inv_len;
        context->directions[idx][2] = dz * inv_len;
        context->lengths[idx] = sqrt(length_sq);
        context->centers[idx][0] = (end1[0] + end2[0]) * 0.5;
        context->centers[idx][1] = (end1[1] + end2[1]) * 0.5;
        context->centers[idx][2] = (end1[2] + end2[2]) * 0.5;
        context->min_z[idx] = end1[2] < end2[2] ? end1[2] : end2[2];
        context->max_z[idx] = end1[2] > end2[2] ? end1[2] : end2[2];
        context->count++;
    }

    ProGeomitemdataFree(&edge_data);
    return PRO_TK_NO_ERROR;
}

static ProError CodexVisitSurfaceContourCollectLineEdges(
    ProContour contour,
    ProError status,
    ProAppData app_data)
{
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    return ProContourEdgeVisit(
        ((CodexEdgeReferenceContext *)app_data)->surface,
        contour,
        CodexVisitContourLineEdge,
        NULL,
        app_data);
}

static ProError CodexCollectLineEdgeSelectionsOnSurface(
    ProSolid solid,
    ProSurface surface,
    CodexEdgeReferenceContext *context)
{
    if (context == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    memset(context, 0, sizeof(*context));
    context->solid = solid;
    context->surface = surface;
    return ProSurfaceContourVisit(surface, CodexVisitSurfaceContourCollectLineEdges, NULL, context);
}

static ProError CodexAppendLineEdgeSelectionsFromSurface(
    ProSolid solid,
    ProSurface surface,
    CodexEdgeReferenceContext *context)
{
    ProError status;

    if (context == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    context->solid = solid;
    context->surface = surface;
    status = ProSurfaceContourVisit(surface, CodexVisitSurfaceContourCollectLineEdges, NULL, context);
    if (status == PRO_TK_E_NOT_FOUND)
    {
        return PRO_TK_NO_ERROR;
    }
    return status;
}

static ProError CodexVisitContourAnyEdge(
    ProEdge edge,
    ProError status,
    ProAppData app_data)
{
    CodexEdgeReferenceContext *context = (CodexEdgeReferenceContext *)app_data;
    ProGeomitem edge_item;
    ProSelection edge_sel = NULL;
    int idx;

    if (status != PRO_TK_NO_ERROR || context == NULL)
    {
        return status;
    }
    if (context->count >= 32)
    {
        return PRO_TK_NO_ERROR;
    }

    status = ProEdgeToGeomitem(context->solid, edge, &edge_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return PRO_TK_NO_ERROR;
    }
    status = ProSelectionAlloc(NULL, &edge_item, &edge_sel);
    if (status != PRO_TK_NO_ERROR || edge_sel == NULL)
    {
        return PRO_TK_NO_ERROR;
    }

    idx = context->count;
    context->selections[idx] = edge_sel;
    context->directions[idx][0] = 0.0;
    context->directions[idx][1] = 0.0;
    context->directions[idx][2] = 0.0;
    context->lengths[idx] = 1.0;
    context->centers[idx][0] = 0.0;
    context->centers[idx][1] = 0.0;
    context->centers[idx][2] = 0.0;
    context->min_z[idx] = -1.0;
    context->max_z[idx] = 1.0;
    context->count++;
    return PRO_TK_NO_ERROR;
}

static ProError CodexVisitSurfaceContourCollectAnyEdges(
    ProContour contour,
    ProError status,
    ProAppData app_data)
{
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    return ProContourEdgeVisit(
        ((CodexEdgeReferenceContext *)app_data)->surface,
        contour,
        CodexVisitContourAnyEdge,
        NULL,
        app_data);
}

static ProError CodexAppendAnyEdgeSelectionsFromSurface(
    ProSolid solid,
    ProSurface surface,
    CodexEdgeReferenceContext *context)
{
    ProError status;

    if (context == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    context->solid = solid;
    context->surface = surface;
    status = ProSurfaceContourVisit(surface, CodexVisitSurfaceContourCollectAnyEdges, NULL, context);
    if (status == PRO_TK_E_NOT_FOUND)
    {
        return PRO_TK_NO_ERROR;
    }
    return status;
}

static const char *CodexCurveTypeLabel(ProEnttype type)
{
    switch (type)
    {
    case PRO_ENT_LINE:
        return "line";
    case PRO_ENT_ARC:
        return "arc";
    case PRO_ENT_CIRCLE:
        return "circle";
    case PRO_ENT_SPLINE:
        return "spline";
    case PRO_ENT_B_SPLINE:
        return "b_spline";
    case PRO_ENT_ELLIPSE:
        return "ellipse";
    default:
        return "other";
    }
}

static int CodexCompareEdgeYDesc(const void *left, const void *right)
{
    const CodexEdgeYSortRecord *a = (const CodexEdgeYSortRecord *)left;
    const CodexEdgeYSortRecord *b = (const CodexEdgeYSortRecord *)right;
    if (a->center_y < b->center_y)
    {
        return 1;
    }
    if (a->center_y > b->center_y)
    {
        return -1;
    }
    if (a->edge_id < b->edge_id)
    {
        return -1;
    }
    if (a->edge_id > b->edge_id)
    {
        return 1;
    }
    return 0;
}

static ProError CodexVisitCylinderSurfacePick(
    ProSurface surface,
    ProError status,
    ProAppData app_data)
{
    CodexCylinderSurfacePickContext *context = (CodexCylinderSurfacePickContext *)app_data;
    ProGeomitemdata *surface_data = NULL;
    ProSrftype surface_type = PRO_SRF_NONE;
    ProUvParam uv_min = {0.0, 0.0};
    ProUvParam uv_max = {0.0, 0.0};
    ProSurfaceOrient orient;
    ProSurfaceshapedata shape_data;
    ProVector axis_dir;
    Pro3dPnt origin;
    int surface_id = -1;
    double radius = 0.0;
    double dir_len;
    double dot_y;
    double radial_dist;
    double score;
    int axis_idx;

    if (status != PRO_TK_NO_ERROR || context == NULL)
    {
        return status;
    }

    memset(&orient, 0, sizeof(orient));
    memset(&shape_data, 0, sizeof(shape_data));
    memset(axis_dir, 0, sizeof(axis_dir));
    memset(origin, 0, sizeof(origin));

    status = ProSurfaceDataGet(surface, &surface_data);
    if (status != PRO_TK_NO_ERROR || surface_data == NULL)
    {
        if (surface_data != NULL) ProGeomitemdataFree(&surface_data);
        return PRO_TK_NO_ERROR;
    }

    status = ProSurfacedataGet(
        surface_data->data.p_surface_data,
        &surface_type,
        uv_min,
        uv_max,
        &orient,
        &shape_data,
        &surface_id);
    if (status != PRO_TK_NO_ERROR || surface_type != PRO_SRF_CYL)
    {
        ProGeomitemdataFree(&surface_data);
        return PRO_TK_NO_ERROR;
    }

    status = ProCylinderdataGet(&shape_data, NULL, NULL, axis_dir, origin, &radius);
    if (status != PRO_TK_NO_ERROR)
    {
        ProGeomitemdataFree(&surface_data);
        return PRO_TK_NO_ERROR;
    }

    dir_len = sqrt(
        axis_dir[0] * axis_dir[0] +
        axis_dir[1] * axis_dir[1] +
        axis_dir[2] * axis_dir[2]);
    if (dir_len <= 1.0e-9)
    {
        ProGeomitemdataFree(&surface_data);
        return PRO_TK_NO_ERROR;
    }

    dot_y = fabs(axis_dir[1] / dir_len);
    radial_dist = sqrt(origin[0] * origin[0] + origin[2] * origin[2]);

    /* Prefer the shaft cylinder: Y-aligned, centered, and smaller radius. */
    score = ((1.0 - dot_y) * 100000.0) + (radial_dist * 1000.0) + radius;
    if (context->best_surface_id < 0 || score < context->best_score)
    {
        context->best_surface_id = surface_id;
        context->best_score = score;
        context->best_radius = radius;
        for (axis_idx = 0; axis_idx < 3; ++axis_idx)
        {
            context->best_origin[axis_idx] = origin[axis_idx];
            context->best_axis_dir[axis_idx] = axis_dir[axis_idx] / dir_len;
        }
    }

    ProGeomitemdataFree(&surface_data);
    return PRO_TK_NO_ERROR;
}

static ProError CodexVisitAxisMatchToTarget(
    ProAxis axis,
    ProError status,
    ProAppData app_data)
{
    CodexAxisMatchContext *context = (CodexAxisMatchContext *)app_data;
    ProGeomitemdata *axis_data = NULL;
    Pro3dPnt p1;
    Pro3dPnt p2;
    ProVector vec;
    ProVector unit_vec;
    ProVector cross_vec;
    double len;
    double parallel_gap;
    double x01;
    double y01;
    double z01;
    double dist_sq;
    double score;
    int axis_id = -1;

    if (status != PRO_TK_NO_ERROR || context == NULL)
    {
        return status;
    }

    status = ProAxisIdGet(axis, &axis_id);
    if (status != PRO_TK_NO_ERROR)
    {
        return PRO_TK_NO_ERROR;
    }
    status = ProAxisDataGet(axis, &axis_data);
    if (status != PRO_TK_NO_ERROR || axis_data == NULL || axis_data->data.p_curve_data == NULL)
    {
        if (axis_data != NULL) ProGeomitemdataFree(&axis_data);
        return PRO_TK_NO_ERROR;
    }
    status = ProLinedataGet(axis_data->data.p_curve_data, p1, p2);
    if (status != PRO_TK_NO_ERROR)
    {
        ProGeomitemdataFree(&axis_data);
        return PRO_TK_NO_ERROR;
    }

    vec[0] = p2[0] - p1[0];
    vec[1] = p2[1] - p1[1];
    vec[2] = p2[2] - p1[2];
    len = sqrt(vec[0] * vec[0] + vec[1] * vec[1] + vec[2] * vec[2]);
    if (len <= 1.0e-9)
    {
        ProGeomitemdataFree(&axis_data);
        return PRO_TK_NO_ERROR;
    }

    unit_vec[0] = vec[0] / len;
    unit_vec[1] = vec[1] / len;
    unit_vec[2] = vec[2] / len;
    cross_vec[0] = unit_vec[1] * context->target_axis_dir[2] - unit_vec[2] * context->target_axis_dir[1];
    cross_vec[1] = unit_vec[2] * context->target_axis_dir[0] - unit_vec[0] * context->target_axis_dir[2];
    cross_vec[2] = unit_vec[0] * context->target_axis_dir[1] - unit_vec[1] * context->target_axis_dir[0];
    parallel_gap = sqrt(
        cross_vec[0] * cross_vec[0] +
        cross_vec[1] * cross_vec[1] +
        cross_vec[2] * cross_vec[2]);

    x01 = context->target_origin[0] - p1[0];
    y01 = context->target_origin[1] - p1[1];
    z01 = context->target_origin[2] - p1[2];
    cross_vec[0] = unit_vec[1] * z01 - unit_vec[2] * y01;
    cross_vec[1] = unit_vec[2] * x01 - unit_vec[0] * z01;
    cross_vec[2] = unit_vec[0] * y01 - unit_vec[1] * x01;
    dist_sq =
        cross_vec[0] * cross_vec[0] +
        cross_vec[1] * cross_vec[1] +
        cross_vec[2] * cross_vec[2];

    score = (parallel_gap * 100000.0) + dist_sq;
    if (context->best_axis_id < 0 || score < context->best_score)
    {
        context->best_axis_id = axis_id;
        context->best_score = score;
    }

    ProGeomitemdataFree(&axis_data);
    return PRO_TK_NO_ERROR;
}

static ProError CodexFindPrimaryCylinderSurfaceSelection(
    ProSolid solid,
    ProSelection *surface_sel_out,
    Pro3dPnt axis_origin_out,
    ProVector axis_dir_out,
    double *radius_out)
{
    ProError status;
    ProSolidBody *bodies = NULL;
    int body_count = 0;
    int body_index;
    CodexCylinderSurfacePickContext surface_context;
    ProSurface surface;
    ProGeomitem surface_item;

    if (solid == NULL || surface_sel_out == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }
    *surface_sel_out = NULL;
    memset(&surface_context, 0, sizeof(surface_context));
    surface_context.solid = solid;
    surface_context.best_surface_id = -1;
    surface_context.best_score = 1.0e100;

    status = ProSolidBodiesCollect(solid, &bodies);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArraySizeGet((ProArray)bodies, &body_count);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        for (body_index = 0; body_index < body_count; ++body_index)
        {
            status = ProSolidBodySurfaceVisit(&bodies[body_index], CodexVisitCylinderSurfacePick, &surface_context);
            if (status != PRO_TK_NO_ERROR)
            {
                break;
            }
        }
    }
    if (bodies != NULL)
    {
        ProArrayFree((ProArray *)&bodies);
    }
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    if (surface_context.best_surface_id < 0)
    {
        return PRO_TK_E_NOT_FOUND;
    }

    status = ProSurfaceInit(solid, surface_context.best_surface_id, &surface);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    status = ProSurfaceToGeomitem(solid, surface, &surface_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    status = ProSelectionAlloc(NULL, &surface_item, surface_sel_out);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    if (axis_origin_out != NULL)
    {
        axis_origin_out[0] = surface_context.best_origin[0];
        axis_origin_out[1] = surface_context.best_origin[1];
        axis_origin_out[2] = surface_context.best_origin[2];
    }
    if (axis_dir_out != NULL)
    {
        axis_dir_out[0] = surface_context.best_axis_dir[0];
        axis_dir_out[1] = surface_context.best_axis_dir[1];
        axis_dir_out[2] = surface_context.best_axis_dir[2];
    }
    if (radius_out != NULL)
    {
        *radius_out = surface_context.best_radius;
    }
    return PRO_TK_NO_ERROR;
}

static ProError CodexCreateDatumAxisFromCylinderSurface(
    ProSolid solid,
    ProSelection cylinder_surface_sel,
    ProSelection *axis_sel_out)
{
    ProError status = PRO_TK_NO_ERROR;
    ProErrorlist errors;
    ProModelitem model_item;
    ProSelection model_sel = NULL;
    ProFeature feature;
    ProFeatureCreateOptions *opts = NULL;
    ProElement root = NULL;
    ProElement elem_feature_type = NULL;
    ProElement elem_feature_name = NULL;
    ProElement elem_constraints = NULL;
    ProElement elem_constraint = NULL;
    ProElement elem_constr_type = NULL;
    ProElement elem_constr_ref = NULL;
    ProReference surface_ref = NULL;
    ProSurface cylinder_surface = NULL;
    ProGeomitemdata *surface_data = NULL;
    ProSrftype surface_type = PRO_SRF_NONE;
    ProUvParam uv_min = {0.0, 0.0};
    ProUvParam uv_max = {0.0, 0.0};
    ProSurfaceOrient surface_orient;
    ProSurfaceshapedata shape_data;
    int surface_id = -1;
    Pro3dPnt axis_origin;
    ProVector axis_dir;
    double radius = 0.0;
    CodexAxisMatchContext axis_context;
    ProAxis axis;
    ProGeomitem axis_item;
    wchar_t axis_feature_name[PRO_NAME_SIZE];
    char line[192];

    if (solid == NULL || cylinder_surface_sel == NULL || axis_sel_out == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }
    *axis_sel_out = NULL;
    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&model_item, 0, sizeof(model_item));
    memset(&surface_orient, 0, sizeof(surface_orient));
    memset(&shape_data, 0, sizeof(shape_data));
    memset(axis_origin, 0, sizeof(axis_origin));
    memset(axis_dir, 0, sizeof(axis_dir));
    memset(&axis_context, 0, sizeof(axis_context));
    ProStringToWstring(axis_feature_name, "CODEX_HELICAL_AXIS");

    status = ProSelectionToReference(cylinder_surface_sel, &surface_ref);
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = CodexSelectionToSurface(cylinder_surface_sel, solid, &cylinder_surface);
    if (status == PRO_TK_NO_ERROR) status = ProSurfaceDataGet(cylinder_surface, &surface_data);
    if (status == PRO_TK_NO_ERROR) status = ProSurfacedataGet(surface_data->data.p_surface_data, &surface_type, uv_min, uv_max, &surface_orient, &shape_data, &surface_id);
    if (status == PRO_TK_NO_ERROR && surface_type != PRO_SRF_CYL) status = PRO_TK_BAD_INPUTS;
    if (status == PRO_TK_NO_ERROR) status = ProCylinderdataGet(&shape_data, NULL, NULL, axis_dir, axis_origin, &radius);
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_FEATURE_TYPE, &elem_feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(elem_feature_type, PRO_FEAT_DATUM_AXIS);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem_feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_FEATURE_NAME, &elem_feature_name);
    if (status == PRO_TK_NO_ERROR) status = ProElementWstringSet(elem_feature_name, axis_feature_name);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem_feature_name);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_DTMAXIS_CONSTRAINTS, &elem_constraints);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem_constraints);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_DTMAXIS_CONSTRAINT, &elem_constraint);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_constraints, NULL, elem_constraint);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_DTMAXIS_CONSTR_TYPE, &elem_constr_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(elem_constr_type, PRO_DTMAXIS_CONSTR_TYPE_THRU);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_constraint, NULL, elem_constr_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_DTMAXIS_CONSTR_REF, &elem_constr_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(elem_constr_ref, surface_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_constraint, NULL, elem_constr_ref);
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(0, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    snprintf(line, sizeof(line), "helical_create_axis=%d(%s)", status, CodexErrorLabel(status));
    CodexAppendDebugFile(line);
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    axis_context.solid = solid;
    axis_context.best_axis_id = -1;
    axis_context.best_score = 1.0e100;
    axis_context.target_origin[0] = axis_origin[0];
    axis_context.target_origin[1] = axis_origin[1];
    axis_context.target_origin[2] = axis_origin[2];
    axis_context.target_axis_dir[0] = axis_dir[0];
    axis_context.target_axis_dir[1] = axis_dir[1];
    axis_context.target_axis_dir[2] = axis_dir[2];

    status = ProSolidAxisVisit(solid, CodexVisitAxisMatchToTarget, NULL, &axis_context);
    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_NOT_FOUND)
    {
        goto cleanup;
    }
    if (axis_context.best_axis_id < 0)
    {
        status = PRO_TK_E_NOT_FOUND;
        goto cleanup;
    }
    status = ProAxisInit(solid, axis_context.best_axis_id, &axis);
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProAxisToGeomitem(solid, axis, &axis_item);
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProSelectionAlloc(NULL, &axis_item, axis_sel_out);
    if (status == PRO_TK_NO_ERROR)
    {
        snprintf(line, sizeof(line), "helical_new_axis=axis_id:%d;radius:%.6f", axis_context.best_axis_id, radius);
        CodexAppendDebugFile(line);
    }

cleanup:
    if (surface_data != NULL) ProGeomitemdataFree(&surface_data);
    if (surface_ref != NULL) ProReferenceFree(&surface_ref);
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    if (root != NULL) ProElementFree(&root);
    return status;
}

static ProError CodexFindAxisSelectionFromFeatureId(
    ProSolid solid,
    int feature_id,
    ProSelection *axis_sel_out)
{
    ProError status = PRO_TK_NO_ERROR;
    ProModelitem model_item;
    CodexFeatureSurfaceVisitContext visit_context;

    if (solid == NULL || feature_id < 0 || axis_sel_out == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *axis_sel_out = NULL;
    memset(&model_item, 0, sizeof(model_item));
    memset(&visit_context, 0, sizeof(visit_context));

    status = ProModelitemInit((ProMdl)solid, feature_id, PRO_FEATURE, &model_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProFeatureGeomitemVisit(
        (ProFeature *)&model_item,
        PRO_AXIS,
        CodexVisitFirstFeatureSurface,
        NULL,
        (ProAppData)&visit_context);
    if (status == PRO_TK_NO_ERROR && visit_context.selection != NULL)
    {
        *axis_sel_out = visit_context.selection;
        visit_context.selection = NULL;
        return PRO_TK_NO_ERROR;
    }

    if (visit_context.selection != NULL)
    {
        ProSelectionFree(&visit_context.selection);
    }
    return (status == PRO_TK_NO_ERROR) ? PRO_TK_E_NOT_FOUND : status;
}

static ProError CodexFindCurveSelectionFromFeatureId(
    ProSolid solid,
    int feature_id,
    ProSelection *curve_sel_out)
{
    ProError status = PRO_TK_NO_ERROR;
    ProModelitem model_item;
    CodexFeatureSurfaceVisitContext visit_context;

    if (solid == NULL || feature_id < 0 || curve_sel_out == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *curve_sel_out = NULL;
    memset(&model_item, 0, sizeof(model_item));
    memset(&visit_context, 0, sizeof(visit_context));

    status = ProModelitemInit((ProMdl)solid, feature_id, PRO_FEATURE, &model_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProFeatureGeomitemVisit(
        (ProFeature *)&model_item,
        PRO_CURVE,
        CodexVisitFirstFeatureSurface,
        NULL,
        (ProAppData)&visit_context);
    if (status == PRO_TK_NO_ERROR && visit_context.selection != NULL)
    {
        *curve_sel_out = visit_context.selection;
        visit_context.selection = NULL;
        return PRO_TK_NO_ERROR;
    }

    if (visit_context.selection != NULL)
    {
        ProSelectionFree(&visit_context.selection);
    }
    return (status == PRO_TK_NO_ERROR) ? PRO_TK_E_NOT_FOUND : status;
}

static ProError CodexFindCsysSelectionFromFeatureId(
    ProSolid solid,
    int feature_id,
    ProSelection *csys_sel_out)
{
    ProError status = PRO_TK_NO_ERROR;
    ProModelitem model_item;
    CodexFeatureSurfaceVisitContext visit_context;

    if (solid == NULL || feature_id < 0 || csys_sel_out == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *csys_sel_out = NULL;
    memset(&model_item, 0, sizeof(model_item));
    memset(&visit_context, 0, sizeof(visit_context));

    status = ProModelitemInit((ProMdl)solid, feature_id, PRO_FEATURE, &model_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProFeatureGeomitemVisit(
        (ProFeature *)&model_item,
        PRO_CSYS,
        CodexVisitFirstFeatureSurface,
        NULL,
        (ProAppData)&visit_context);
    if (status == PRO_TK_NO_ERROR && visit_context.selection != NULL)
    {
        *csys_sel_out = visit_context.selection;
        visit_context.selection = NULL;
        return PRO_TK_NO_ERROR;
    }

    if (visit_context.selection != NULL)
    {
        ProSelectionFree(&visit_context.selection);
    }
    return (status == PRO_TK_NO_ERROR) ? PRO_TK_E_NOT_FOUND : status;
}

static ProError CodexCreateDatumAxisFromNamedPlanes(
    ProSolid solid,
    const wchar_t *plane1_name,
    const wchar_t *plane2_name,
    int *feature_id_out)
{
    ProError status = PRO_TK_NO_ERROR;
    ProErrorlist errors;
    ProModelitem model_item;
    ProSelection model_sel = NULL;
    ProSelection plane1_sel = NULL;
    ProSelection plane2_sel = NULL;
    ProFeature feature;
    ProFeatureCreateOptions *opts = NULL;
    ProElement root = NULL;
    ProElement elem_feature_type = NULL;
    ProElement elem_feature_name = NULL;
    ProElement elem_constraints = NULL;
    ProElement elem_constraint = NULL;
    ProElement elem_constr_type = NULL;
    ProElement elem_constr_ref = NULL;
    ProReference plane1_ref = NULL;
    ProReference plane2_ref = NULL;
    wchar_t axis_feature_name[PRO_NAME_SIZE];
    char line[192];

    if (solid == NULL || plane1_name == NULL || plane2_name == NULL || feature_id_out == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }
    *feature_id_out = -1;
    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&model_item, 0, sizeof(model_item));
    ProStringToWstring(axis_feature_name, "CODEX_HELICAL_AXIS");

    status = CodexFindNamedSurfaceSelection(solid, plane1_name, &plane1_sel);
    if (status == PRO_TK_NO_ERROR) status = CodexFindNamedSurfaceSelection(solid, plane2_name, &plane2_sel);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionToReference(plane1_sel, &plane1_ref);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionToReference(plane2_sel, &plane2_ref);
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_FEATURE_TYPE, &elem_feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(elem_feature_type, PRO_FEAT_DATUM_AXIS);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem_feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_FEATURE_NAME, &elem_feature_name);
    if (status == PRO_TK_NO_ERROR) status = ProElementWstringSet(elem_feature_name, axis_feature_name);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem_feature_name);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_DTMAXIS_CONSTRAINTS, &elem_constraints);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem_constraints);

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_DTMAXIS_CONSTRAINT, &elem_constraint);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_constraints, NULL, elem_constraint);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_DTMAXIS_CONSTR_TYPE, &elem_constr_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(elem_constr_type, PRO_DTMAXIS_CONSTR_TYPE_THRU);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_constraint, NULL, elem_constr_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_DTMAXIS_CONSTR_REF, &elem_constr_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(elem_constr_ref, plane1_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_constraint, NULL, elem_constr_ref);

    elem_constraint = NULL;
    elem_constr_type = NULL;
    elem_constr_ref = NULL;
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_DTMAXIS_CONSTRAINT, &elem_constraint);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_constraints, NULL, elem_constraint);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_DTMAXIS_CONSTR_TYPE, &elem_constr_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(elem_constr_type, PRO_DTMAXIS_CONSTR_TYPE_THRU);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_constraint, NULL, elem_constr_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_DTMAXIS_CONSTR_REF, &elem_constr_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(elem_constr_ref, plane2_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_constraint, NULL, elem_constr_ref);
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(0, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    snprintf(line, sizeof(line), "helical_create_axis_two_planes=%d(%s)", status, CodexErrorLabel(status));
    CodexAppendDebugFile(line);
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    snprintf(line, sizeof(line), "helical_new_axis=feature_id:%d;planes:RIGHT+FRONT", feature.id);
    CodexAppendDebugFile(line);
    g_codex_last_helical_axis_feature_id = feature.id;
    *feature_id_out = feature.id;
    return PRO_TK_NO_ERROR;

cleanup:
    CodexAppendDebugFile("helical_axis_cleanup=begin");
    if (plane1_ref != NULL)
    {
        /*
         * Observed in Creo repro runs: axis creation succeeds, but freeing the
         * input plane references here can block the thread. Prefer a tiny leak
         * over hanging the whole rebuild chain.
         */
        CodexAppendDebugFile("helical_axis_cleanup=skip_free_plane1_ref");
        plane1_ref = NULL;
    }
    if (plane2_ref != NULL)
    {
        CodexAppendDebugFile("helical_axis_cleanup=skip_free_plane2_ref");
        plane2_ref = NULL;
    }
    if (plane1_sel != NULL)
    {
        CodexAppendDebugFile("helical_axis_cleanup=free_plane1_sel_before");
        ProSelectionFree(&plane1_sel);
        CodexAppendDebugFile("helical_axis_cleanup=free_plane1_sel_after");
    }
    if (plane2_sel != NULL)
    {
        CodexAppendDebugFile("helical_axis_cleanup=free_plane2_sel_before");
        ProSelectionFree(&plane2_sel);
        CodexAppendDebugFile("helical_axis_cleanup=free_plane2_sel_after");
    }
    if (opts != NULL)
    {
        CodexAppendDebugFile("helical_axis_cleanup=free_opts_before");
        ProArrayFree((ProArray *)&opts);
        CodexAppendDebugFile("helical_axis_cleanup=free_opts_after");
    }
    if (model_sel != NULL)
    {
        CodexAppendDebugFile("helical_axis_cleanup=free_model_sel_before");
        ProSelectionFree(&model_sel);
        CodexAppendDebugFile("helical_axis_cleanup=free_model_sel_after");
    }
    if (root != NULL)
    {
        CodexAppendDebugFile("helical_axis_cleanup=free_root_before");
        ProElementFree(&root);
        CodexAppendDebugFile("helical_axis_cleanup=free_root_after");
    }
    CodexAppendDebugFile("helical_axis_cleanup=end");
    return status;
}

static ProError CodexFindAxisSelectionFromCylindricalSurface(
    ProSolid solid,
    ProSelection *axis_sel_out)
{
    ProError status;
    ProSolidBody *bodies = NULL;
    int body_count = 0;
    int body_index;
    CodexCylinderSurfacePickContext surface_context;
    CodexAxisMatchContext axis_context;
    ProAxis axis;
    ProGeomitem axis_item;
    char line[192];

    if (solid == NULL || axis_sel_out == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }
    *axis_sel_out = NULL;
    memset(&surface_context, 0, sizeof(surface_context));
    surface_context.solid = solid;
    surface_context.best_surface_id = -1;
    surface_context.best_score = 1.0e100;

    status = ProSolidBodiesCollect(solid, &bodies);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArraySizeGet((ProArray)bodies, &body_count);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        for (body_index = 0; body_index < body_count; ++body_index)
        {
            status = ProSolidBodySurfaceVisit(&bodies[body_index], CodexVisitCylinderSurfacePick, &surface_context);
            if (status != PRO_TK_NO_ERROR)
            {
                break;
            }
        }
    }
    if (bodies != NULL)
    {
        ProArrayFree((ProArray *)&bodies);
    }
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    if (surface_context.best_surface_id < 0)
    {
        return PRO_TK_E_NOT_FOUND;
    }

    snprintf(
        line,
        sizeof(line),
        "helical_cyl_surface=id:%d;origin:(%.6f,%.6f,%.6f);axis:(%.6f,%.6f,%.6f);radius:%.6f",
        surface_context.best_surface_id,
        surface_context.best_origin[0],
        surface_context.best_origin[1],
        surface_context.best_origin[2],
        surface_context.best_axis_dir[0],
        surface_context.best_axis_dir[1],
        surface_context.best_axis_dir[2],
        surface_context.best_radius);
    CodexAppendDebugFile(line);

    memset(&axis_context, 0, sizeof(axis_context));
    axis_context.solid = solid;
    axis_context.best_axis_id = -1;
    axis_context.best_score = 1.0e100;
    axis_context.target_origin[0] = surface_context.best_origin[0];
    axis_context.target_origin[1] = surface_context.best_origin[1];
    axis_context.target_origin[2] = surface_context.best_origin[2];
    axis_context.target_axis_dir[0] = surface_context.best_axis_dir[0];
    axis_context.target_axis_dir[1] = surface_context.best_axis_dir[1];
    axis_context.target_axis_dir[2] = surface_context.best_axis_dir[2];

    status = ProSolidAxisVisit(solid, CodexVisitAxisMatchToTarget, NULL, &axis_context);
    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_NOT_FOUND)
    {
        return status;
    }
    if (axis_context.best_axis_id < 0)
    {
        return PRO_TK_E_NOT_FOUND;
    }

    snprintf(
        line,
        sizeof(line),
        "helical_cyl_axis_match=axis_id:%d;score:%.9f",
        axis_context.best_axis_id,
        axis_context.best_score);
    CodexAppendDebugFile(line);

    status = ProAxisInit(solid, axis_context.best_axis_id, &axis);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    status = ProAxisToGeomitem(solid, axis, &axis_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    return ProSelectionAlloc(NULL, &axis_item, axis_sel_out);
}

static ProError CodexVisitAxisPickByCenterline(
    ProAxis axis,
    ProError status,
    ProAppData app_data)
{
    CodexAxisPickContext *context = (CodexAxisPickContext *)app_data;
    ProGeomitemdata *axis_data = NULL;
    Pro3dPnt p1;
    Pro3dPnt p2;
    ProVector vec;
    double len;
    double dot_y;
    double mid_dist;
    double score;
    int axis_id = -1;

    if (status != PRO_TK_NO_ERROR || context == NULL)
    {
        return status;
    }

    status = ProAxisIdGet(axis, &axis_id);
    if (status != PRO_TK_NO_ERROR)
    {
        return PRO_TK_NO_ERROR;
    }
    status = ProAxisDataGet(axis, &axis_data);
    if (status != PRO_TK_NO_ERROR || axis_data == NULL || axis_data->data.p_curve_data == NULL)
    {
        if (axis_data != NULL) ProGeomitemdataFree(&axis_data);
        return PRO_TK_NO_ERROR;
    }
    status = ProLinedataGet(axis_data->data.p_curve_data, p1, p2);
    if (status != PRO_TK_NO_ERROR)
    {
        ProGeomitemdataFree(&axis_data);
        return PRO_TK_NO_ERROR;
    }

    vec[0] = p2[0] - p1[0];
    vec[1] = p2[1] - p1[1];
    vec[2] = p2[2] - p1[2];
    len = sqrt(vec[0] * vec[0] + vec[1] * vec[1] + vec[2] * vec[2]);
    if (len <= 1.0e-9)
    {
        ProGeomitemdataFree(&axis_data);
        return PRO_TK_NO_ERROR;
    }
    dot_y = fabs(vec[1] / len);
    mid_dist = sqrt(
        ((p1[0] + p2[0]) * 0.5) * ((p1[0] + p2[0]) * 0.5) +
        ((p1[1] + p2[1]) * 0.5) * ((p1[1] + p2[1]) * 0.5) +
        ((p1[2] + p2[2]) * 0.5) * ((p1[2] + p2[2]) * 0.5));

    /* Prefer axes parallel to model Y and passing through origin/center. */
    score = ((1.0 - dot_y) * 1000.0) + mid_dist;
    if (context->best_axis_id < 0 || score < context->best_score)
    {
        context->best_axis_id = axis_id;
        context->best_score = score;
    }

    ProGeomitemdataFree(&axis_data);
    return PRO_TK_NO_ERROR;
}

static ProError CodexFindCenterlineAxisSelection(
    ProSolid solid,
    ProSelection *axis_sel_out)
{
    ProError status;
    CodexAxisPickContext context;
    ProAxis axis;
    ProGeomitem axis_item;

    if (solid == NULL || axis_sel_out == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }
    *axis_sel_out = NULL;
    memset(&context, 0, sizeof(context));
    context.solid = solid;
    context.best_axis_id = -1;
    context.best_score = 1.0e100;

    status = ProSolidAxisVisit(solid, CodexVisitAxisPickByCenterline, NULL, &context);
    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_NOT_FOUND)
    {
        return status;
    }
    if (context.best_axis_id < 0)
    {
        return PRO_TK_E_NOT_FOUND;
    }
    status = ProAxisInit(solid, context.best_axis_id, &axis);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    status = ProAxisToGeomitem(solid, axis, &axis_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    return ProSelectionAlloc(NULL, &axis_item, axis_sel_out);
}

static ProError CodexVisitEdgeCollectYSort(
    ProEdge edge,
    ProError status,
    ProAppData app_data)
{
    CodexEdgeYSortContext *context = (CodexEdgeYSortContext *)app_data;
    ProGeomitem edge_item;
    ProGeomitemdata *edge_data = NULL;
    ProCurvedata *curve_data = NULL;
    ProEnttype curve_type = PRO_ENT_NONE;
    int i;

    if (status != PRO_TK_NO_ERROR || context == NULL)
    {
        return status;
    }
    if (context->record_count >= (int)(sizeof(context->records) / sizeof(context->records[0])))
    {
        return PRO_TK_NO_ERROR;
    }

    status = ProEdgeToGeomitem(context->solid, edge, &edge_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return PRO_TK_NO_ERROR;
    }

    for (i = 0; i < context->seen_count; ++i)
    {
        if (context->seen_ids[i] == edge_item.id)
        {
            return PRO_TK_NO_ERROR;
        }
    }

    status = ProEdgeDataGet(edge, &edge_data);
    if (status != PRO_TK_NO_ERROR || edge_data == NULL)
    {
        return PRO_TK_NO_ERROR;
    }

    curve_data = PRO_CURVE_DATA(edge_data);
    if (curve_data == NULL)
    {
        ProGeomitemdataFree(&edge_data);
        return PRO_TK_NO_ERROR;
    }

    status = ProCurvedataTypeGet(curve_data, &curve_type);
    if (status == PRO_TK_NO_ERROR)
    {
        CodexEdgeYSortRecord *record = &context->records[context->record_count];
        record->edge_id = edge_item.id;
        record->curve_type = curve_type;
        record->center_y = 0.0;
        record->metric_value = 0.0;

        if (curve_type == PRO_ENT_LINE)
        {
            Pro3dPnt end1;
            Pro3dPnt end2;
            if (ProLinedataGet(curve_data, end1, end2) == PRO_TK_NO_ERROR)
            {
                record->center_y = (end1[1] + end2[1]) * 0.5;
                record->metric_value = sqrt(
                    (end2[0] - end1[0]) * (end2[0] - end1[0]) +
                    (end2[1] - end1[1]) * (end2[1] - end1[1]) +
                    (end2[2] - end1[2]) * (end2[2] - end1[2]));
            }
        }
        else if (curve_type == PRO_ENT_ARC)
        {
            record->center_y = curve_data->arc.origin[1];
            record->metric_value = curve_data->arc.radius;
        }
        else if (curve_type == PRO_ENT_CIRCLE)
        {
            record->center_y = curve_data->circle.center[1];
            record->metric_value = curve_data->circle.radius;
        }

        if (context->seen_count < (int)(sizeof(context->seen_ids) / sizeof(context->seen_ids[0])))
        {
            context->seen_ids[context->seen_count++] = edge_item.id;
        }
        context->record_count++;
    }

    ProGeomitemdataFree(&edge_data);
    return PRO_TK_NO_ERROR;
}

static ProError CodexVisitContourCollectYSortEdges(
    ProContour contour,
    ProError status,
    ProAppData app_data)
{
    CodexEdgeYSortContext *context = (CodexEdgeYSortContext *)app_data;
    if (status != PRO_TK_NO_ERROR || context == NULL)
    {
        return status;
    }
    return ProContourEdgeVisit(context->surface, contour, CodexVisitEdgeCollectYSort, NULL, app_data);
}

static ProError CodexVisitSurfaceCollectYSortEdges(
    ProSurface surface,
    ProError status,
    ProAppData app_data)
{
    CodexEdgeYSortContext *context = (CodexEdgeYSortContext *)app_data;
    if (status != PRO_TK_NO_ERROR || context == NULL)
    {
        return status;
    }
    context->surface = surface;
    return ProSurfaceContourVisit(surface, CodexVisitContourCollectYSortEdges, NULL, app_data);
}

static ProError CodexWriteCurrentSolidEdgesSortedByY(
    ProSolid solid,
    char *summary,
    size_t summary_size)
{
    ProError status;
    ProSolidBody *bodies = NULL;
    int body_count = 0;
    int body_index = 0;
    CodexEdgeYSortContext context;
    FILE *file = NULL;

    if (summary != NULL && summary_size > 0)
    {
        summary[0] = '\0';
    }

    memset(&context, 0, sizeof(context));
    context.solid = solid;

    status = ProSolidBodiesCollect(solid, &bodies);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArraySizeGet((ProArray)bodies, &body_count);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        for (body_index = 0; body_index < body_count; ++body_index)
        {
            status = ProSolidBodySurfaceVisit(&bodies[body_index], CodexVisitSurfaceCollectYSortEdges, &context);
            if (status == PRO_TK_E_NOT_FOUND)
            {
                status = PRO_TK_NO_ERROR;
                continue;
            }
            if (status != PRO_TK_NO_ERROR)
            {
                break;
            }
        }
    }

    if (status == PRO_TK_NO_ERROR)
    {
        qsort(context.records, (size_t)context.record_count, sizeof(context.records[0]), CodexCompareEdgeYDesc);
        file = fopen(CODEX_MODEL_EDGES_SORTED_Y_FILE, "w");
        if (file != NULL)
        {
            int i;
            fprintf(file, "mode=edges_sorted_by_y_desc\n");
            fprintf(file, "count=%d\n", context.record_count);
            for (i = 0; i < context.record_count; ++i)
            {
                fprintf(
                    file,
                    "edge.%d=id:%d;type:%s;center_y=%.6f;metric=%.6f\n",
                    i + 1,
                    context.records[i].edge_id,
                    CodexCurveTypeLabel(context.records[i].curve_type),
                    context.records[i].center_y,
                    context.records[i].metric_value);
            }
            fclose(file);
        }
        if (summary != NULL && summary_size > 0)
        {
            snprintf(summary, summary_size, "; edges exported count=%d file=%s", context.record_count, CODEX_MODEL_EDGES_SORTED_Y_FILE);
        }
    }

    if (bodies != NULL)
    {
        ProArrayFree((ProArray *)&bodies);
    }
    return status;
}

static ProError CodexCollectLowestYEdgeSelection(
    ProSolid solid,
    ProSelection edge_refs[],
    int max_edges,
    int *edge_count)
{
    ProError status;
    ProSolidBody *bodies = NULL;
    int body_count = 0;
    int body_index = 0;
    CodexEdgeYSortContext context;
    ProModelitem edge_item;

    if (edge_refs == NULL || edge_count == NULL || max_edges <= 0)
    {
        return PRO_TK_BAD_INPUTS;
    }
    *edge_count = 0;
    memset(&context, 0, sizeof(context));
    context.solid = solid;

    status = ProSolidBodiesCollect(solid, &bodies);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArraySizeGet((ProArray)bodies, &body_count);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        for (body_index = 0; body_index < body_count; ++body_index)
        {
            status = ProSolidBodySurfaceVisit(&bodies[body_index], CodexVisitSurfaceCollectYSortEdges, &context);
            if (status == PRO_TK_E_NOT_FOUND)
            {
                status = PRO_TK_NO_ERROR;
                continue;
            }
            if (status != PRO_TK_NO_ERROR)
            {
                break;
            }
        }
    }
    if (status == PRO_TK_NO_ERROR && context.record_count > 0)
    {
        int pick_idx;
        qsort(context.records, (size_t)context.record_count, sizeof(context.records[0]), CodexCompareEdgeYDesc);
        pick_idx = context.record_count - 1;
        status = ProModelitemInit((ProMdl)solid, context.records[pick_idx].edge_id, PRO_EDGE, &edge_item);
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProSelectionAlloc(NULL, &edge_item, &edge_refs[0]);
        }
        if (status == PRO_TK_NO_ERROR)
        {
            *edge_count = 1;
            {
                char line[192];
                snprintf(
                    line,
                    sizeof(line),
                    "chamfer_pick=edge_id:%d;center_y:%.6f;metric:%.6f;type:%s",
                    context.records[pick_idx].edge_id,
                    context.records[pick_idx].center_y,
                    context.records[pick_idx].metric_value,
                    CodexCurveTypeLabel(context.records[pick_idx].curve_type));
                CodexAppendDebugFile(line);
            }
        }
    }
    else if (status == PRO_TK_NO_ERROR)
    {
        status = PRO_TK_E_NOT_FOUND;
    }

    if (bodies != NULL)
    {
        ProArrayFree((ProArray *)&bodies);
    }
    return status;
}

static ProError CodexVisitAnySurfaceCollectEdges(
    ProSurface surface,
    ProError status,
    ProAppData app_data)
{
    CodexEdgeReferenceContext *context = (CodexEdgeReferenceContext *)app_data;
    if (status != PRO_TK_NO_ERROR || context == NULL)
    {
        return status;
    }
    return CodexAppendAnyEdgeSelectionsFromSurface(context->solid, surface, context);
}

static ProError CodexVisitRoundRuleEdge(
    ProEdge edge,
    ProError status,
    ProAppData app_data)
{
    CodexRoundRuleCollectContext *context = (CodexRoundRuleCollectContext *)app_data;
    ProGeomitem edge_item;
    ProGeomitemdata *edge_data = NULL;
    ProCurvedata *curve_data = NULL;
    ProEnttype curve_type = PRO_ENT_NONE;
    int i;

    if (status != PRO_TK_NO_ERROR || context == NULL)
    {
        return status;
    }
    if (context->candidate_count >= (int)(sizeof(context->candidates) / sizeof(context->candidates[0])))
    {
        return PRO_TK_NO_ERROR;
    }

    status = ProEdgeToGeomitem(context->solid, edge, &edge_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return PRO_TK_NO_ERROR;
    }
    for (i = 0; i < context->seen_count; ++i)
    {
        if (context->seen_ids[i] == edge_item.id)
        {
            return PRO_TK_NO_ERROR;
        }
    }

    status = ProEdgeDataGet(edge, &edge_data);
    if (status != PRO_TK_NO_ERROR || edge_data == NULL)
    {
        return PRO_TK_NO_ERROR;
    }

    curve_data = PRO_CURVE_DATA(edge_data);
    if (curve_data == NULL)
    {
        ProGeomitemdataFree(&edge_data);
        return PRO_TK_NO_ERROR;
    }

    status = ProCurvedataTypeGet(curve_data, &curve_type);
    if (status == PRO_TK_NO_ERROR &&
        (curve_type == PRO_ENT_CIRCLE || curve_type == PRO_ENT_ARC))
    {
        ProSelection edge_sel = NULL;
        status = ProSelectionAlloc(NULL, &edge_item, &edge_sel);
        if (status == PRO_TK_NO_ERROR && edge_sel != NULL)
        {
            int dup_idx;
            CodexRoundRuleCandidate *candidate = &context->candidates[context->candidate_count];
            candidate->selection = edge_sel;
            candidate->edge_id = edge_item.id;
            candidate->curve_type = curve_type;
            candidate->center_x = (curve_type == PRO_ENT_CIRCLE) ? curve_data->circle.center[0] : curve_data->arc.origin[0];
            candidate->center_y = (curve_type == PRO_ENT_CIRCLE) ? curve_data->circle.center[1] : curve_data->arc.origin[1];
            candidate->center_z = (curve_type == PRO_ENT_CIRCLE) ? curve_data->circle.center[2] : curve_data->arc.origin[2];
            candidate->radius = (curve_type == PRO_ENT_CIRCLE) ? curve_data->circle.radius : curve_data->arc.radius;

            if (!CodexRoundCandidateGeomValid(candidate))
            {
                ProSelectionFree(&edge_sel);
                ProGeomitemdataFree(&edge_data);
                return PRO_TK_NO_ERROR;
            }
            for (dup_idx = 0; dup_idx < context->candidate_count; ++dup_idx)
            {
                if (CodexRoundIsSameCircle(&context->candidates[dup_idx], candidate))
                {
                    ProSelectionFree(&edge_sel);
                    ProGeomitemdataFree(&edge_data);
                    return PRO_TK_NO_ERROR;
                }
            }

            if (context->seen_count < (int)(sizeof(context->seen_ids) / sizeof(context->seen_ids[0])))
            {
                context->seen_ids[context->seen_count++] = edge_item.id;
            }
            context->candidate_count++;
        }
    }

    ProGeomitemdataFree(&edge_data);
    return PRO_TK_NO_ERROR;
}

static ProError CodexVisitRoundRuleContour(
    ProContour contour,
    ProError status,
    ProAppData app_data)
{
    CodexRoundRuleCollectContext *context = (CodexRoundRuleCollectContext *)app_data;
    if (status != PRO_TK_NO_ERROR || context == NULL)
    {
        return status;
    }
    return ProContourEdgeVisit(context->surface, contour, CodexVisitRoundRuleEdge, NULL, app_data);
}

static ProError CodexVisitRoundRuleSurface(
    ProSurface surface,
    ProError status,
    ProAppData app_data)
{
    CodexRoundRuleCollectContext *context = (CodexRoundRuleCollectContext *)app_data;
    if (status != PRO_TK_NO_ERROR || context == NULL)
    {
        return status;
    }
    context->surface = surface;
    return ProSurfaceContourVisit(surface, CodexVisitRoundRuleContour, NULL, app_data);
}

static int CodexCompareRoundCandidateYDesc(const void *left, const void *right)
{
    const CodexRoundRuleCandidate *a = (const CodexRoundRuleCandidate *)left;
    const CodexRoundRuleCandidate *b = (const CodexRoundRuleCandidate *)right;
    if (a->center_y < b->center_y) return 1;
    if (a->center_y > b->center_y) return -1;
    if (a->radius < b->radius) return 1;
    if (a->radius > b->radius) return -1;
    return 0;
}

static int CodexRoundCandidateGeomValid(const CodexRoundRuleCandidate *candidate)
{
    if (candidate == NULL)
    {
        return 0;
    }
    if (!(candidate->center_x == candidate->center_x)) return 0;
    if (!(candidate->center_y == candidate->center_y)) return 0;
    if (!(candidate->center_z == candidate->center_z)) return 0;
    if (!(candidate->radius == candidate->radius)) return 0;
    if (candidate->radius <= 1.0e-9) return 0;
    return 1;
}

static ProError CodexCollectRoundEdgeSelectionsByRole(
    ProSolid solid,
    const char *round_role,
    double target_radius,
    ProSelection edge_refs[],
    int max_edges,
    int *edge_count)
{
    ProError status;
    ProSolidBody *bodies = NULL;
    int body_count = 0;
    int body_index = 0;
    CodexRoundRuleCollectContext context;
    CodexRoundRuleCandidate sorted[1024];
    int y0_indices[1024];
    double plane_y[256];
    int plane_counts[256];
    double plane_min_r[256];
    double plane_max_r[256];
    int sorted_count = 0;
    int plane_count = 0;
    int i;
    double min_y = 1.0e100;
    double max_y = -1.0e100;
    double y_span = 0.0;
    double y_zero_tol = 0.05;
    double y_plane_tol = 0.05;
    double r_pair_tol = 0.01;
    double y0_plane_y = 0.0;
    int y0_plane_idx = -1;
    double nearest_abs_y = 1.0e100;
    int nearest_idx = -1;
    int y0_count = 0;
    int selected = 0;
    int selected_idx = -1;

    if (edge_refs == NULL || edge_count == NULL || max_edges <= 0)
    {
        return PRO_TK_BAD_INPUTS;
    }
    *edge_count = 0;
    for (i = 0; i < max_edges; ++i)
    {
        edge_refs[i] = NULL;
    }

    memset(&context, 0, sizeof(context));
    context.solid = solid;

    status = ProSolidBodiesCollect(solid, &bodies);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArraySizeGet((ProArray)bodies, &body_count);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        for (body_index = 0; body_index < body_count; ++body_index)
        {
            status = ProSolidBodySurfaceVisit(&bodies[body_index], CodexVisitRoundRuleSurface, &context);
            if (status == PRO_TK_E_NOT_FOUND)
            {
                status = PRO_TK_NO_ERROR;
                continue;
            }
            if (status != PRO_TK_NO_ERROR)
            {
                break;
            }
        }
    }
    if (status != PRO_TK_NO_ERROR)
    {
        if (bodies != NULL) ProArrayFree((ProArray *)&bodies);
        return status;
    }

    for (i = 0; i < context.candidate_count; ++i)
    {
        if (context.candidates[i].center_y < min_y)
        {
            min_y = context.candidates[i].center_y;
        }
        if (context.candidates[i].center_y > max_y)
        {
            max_y = context.candidates[i].center_y;
        }
        sorted[sorted_count++] = context.candidates[i];
    }
    if (sorted_count <= 0)
    {
        if (bodies != NULL) ProArrayFree((ProArray *)&bodies);
        return PRO_TK_E_NOT_FOUND;
    }

    qsort(sorted, (size_t)sorted_count, sizeof(sorted[0]), CodexCompareRoundCandidateYDesc);
    sorted_count = CodexRoundUniqueCandidatesInPlace(sorted, sorted_count);
    if (sorted_count <= 0)
    {
        for (i = 0; i < context.candidate_count; ++i)
        {
            if (context.candidates[i].selection != NULL)
            {
                ProSelectionFree(&context.candidates[i].selection);
            }
        }
        if (bodies != NULL)
        {
            ProArrayFree((ProArray *)&bodies);
        }
        return PRO_TK_E_NOT_FOUND;
    }
    CodexRoundRefreshUsedCurvesFromCandidates(sorted, sorted_count);
    CodexDumpRoundCandidateSetToFile(round_role, sorted, sorted_count, target_radius);
    if (!g_round_plan_ready && round_role != NULL && strcmp(round_role, "primary") == 0)
    {
        CodexRoundStorePlanCandidates(sorted, sorted_count);
        CodexRoundBuildPlannedEdgeIds(NULL, 0);
    }
    {
        char summary_line[192];
        int debug_i;
        snprintf(
            summary_line,
            sizeof(summary_line),
            "round_candidate_pool=role:%s;count:%d;target_radius:%.6f",
            (round_role != NULL && round_role[0] != '\0') ? round_role : "(none)",
            sorted_count,
            target_radius);
        CodexAppendDebugFile(summary_line);
        for (debug_i = 0; debug_i < sorted_count && debug_i < 40; ++debug_i)
        {
            char candidate_line[224];
            snprintf(
                candidate_line,
                sizeof(candidate_line),
                "round_candidate[%d]=id:%d;type:%d;center:(%.6f,%.6f,%.6f);radius:%.6f;used_edge:%d;used_curve:%d",
                debug_i,
                sorted[debug_i].edge_id,
                (int)sorted[debug_i].curve_type,
                sorted[debug_i].center_x,
                sorted[debug_i].center_y,
                sorted[debug_i].center_z,
                sorted[debug_i].radius,
                CodexRoundEdgeIdAlreadyUsed(sorted[debug_i].edge_id),
                CodexRoundCurveAlreadyUsed(&sorted[debug_i]));
            CodexAppendDebugFile(candidate_line);
        }
    }
    y_span = max_y - min_y;
    y_zero_tol = y_span * 0.02;
    if (y_zero_tol < 0.02) y_zero_tol = 0.02;
    if (y_zero_tol > 0.20) y_zero_tol = 0.20;
    y_plane_tol = y_zero_tol;
    if (y_plane_tol < 0.03) y_plane_tol = 0.03;
    memset(plane_counts, 0, sizeof(plane_counts));

    for (i = 0; i < sorted_count; ++i)
    {
        double abs_y = fabs(sorted[i].center_y);
        int p;
        int found_plane = -1;

        if (abs_y < nearest_abs_y)
        {
            nearest_abs_y = abs_y;
            nearest_idx = i;
        }
        for (p = 0; p < plane_count; ++p)
        {
            if (fabs(sorted[i].center_y - plane_y[p]) <= y_plane_tol)
            {
                found_plane = p;
                break;
            }
        }
        if (found_plane < 0)
        {
            if (plane_count < (int)(sizeof(plane_y) / sizeof(plane_y[0])))
            {
                found_plane = plane_count++;
                plane_y[found_plane] = sorted[i].center_y;
                plane_counts[found_plane] = 1;
                plane_min_r[found_plane] = sorted[i].radius;
                plane_max_r[found_plane] = sorted[i].radius;
            }
        }
        else
        {
            int c = plane_counts[found_plane];
            plane_y[found_plane] = ((plane_y[found_plane] * c) + sorted[i].center_y) / (double)(c + 1);
            plane_counts[found_plane] = c + 1;
            if (sorted[i].radius < plane_min_r[found_plane]) plane_min_r[found_plane] = sorted[i].radius;
            if (sorted[i].radius > plane_max_r[found_plane]) plane_max_r[found_plane] = sorted[i].radius;
        }
    }

    {
        double best_abs_y = 1.0e100;
        int p;
        for (p = 0; p < plane_count; ++p)
        {
            if (plane_counts[p] < 2) continue;
            if ((plane_max_r[p] - plane_min_r[p]) < r_pair_tol) continue;
            if (fabs(plane_y[p]) < best_abs_y)
            {
                best_abs_y = fabs(plane_y[p]);
                y0_plane_idx = p;
            }
        }
        if (y0_plane_idx < 0)
        {
            best_abs_y = 1.0e100;
            for (p = 0; p < plane_count; ++p)
            {
                if (fabs(plane_y[p]) < best_abs_y)
                {
                    best_abs_y = fabs(plane_y[p]);
                    y0_plane_idx = p;
                }
            }
        }
    }

    y0_count = 0;
    if (y0_plane_idx >= 0)
    {
        y0_plane_y = plane_y[y0_plane_idx];
        for (i = 0; i < sorted_count; ++i)
        {
            if (fabs(sorted[i].center_y - y0_plane_y) <= y_plane_tol)
            {
                y0_indices[y0_count++] = i;
            }
        }
    }

    if (y0_count <= 0 && nearest_idx >= 0)
    {
        y0_indices[y0_count++] = nearest_idx;
        y0_plane_y = sorted[nearest_idx].center_y;
    }

    /* Prefer pre-planned edge ids generated from the pre-round snapshot. */
    if (g_round_plan_ready && round_role != NULL)
    {
        const CodexRoundRuleCandidate *planned_sig = CodexRoundGetPlannedTarget(round_role);
        int planned_idx = -1;
        planned_idx = CodexRoundFindCandidateBySignature(sorted, sorted_count, planned_sig);
        if (planned_idx >= 0 && !CodexRoundEdgeIdAlreadyUsed(sorted[planned_idx].edge_id))
        {
            if (ProSelectionCopy(sorted[planned_idx].selection, &edge_refs[0]) == PRO_TK_NO_ERROR)
            {
                selected = 1;
                selected_idx = planned_idx;
                {
                    char plan_line[192];
                    snprintf(
                        plan_line,
                        sizeof(plan_line),
                        "round_plan_pick=role:%s;edge_id:%d;idx:%d",
                        round_role,
                        sorted[planned_idx].edge_id,
                        planned_idx);
                    CodexAppendDebugFile(plan_line);
                }
            }
        }
    }

    if (selected <= 0 && round_role != NULL && strcmp(round_role, "tertiary") == 0)
    {
        if (sorted_count > 0 && max_edges > 0)
        {
            int idx = -1;
            int k;
            double y_floor = g_round_primary_center_y;
            if (g_round_secondary_geom_valid && g_round_secondary_candidate.center_y > y_floor)
            {
                y_floor = g_round_secondary_candidate.center_y;
            }
            /* Third round hard rule:
               pick unused curve with y greater than secondary (or primary) and maximize y. */
            for (k = 0; k < sorted_count; ++k)
            {
                if (CodexRoundEdgeIdAlreadyUsed(sorted[k].edge_id))
                {
                    continue;
                }
                if (!CodexRoundCandidateGeomValid(&sorted[k]))
                {
                    continue;
                }
                if (sorted[k].center_y <= y_floor + 1.0e-6)
                {
                    continue;
                }
                idx = k;
                break;
            }
            if (idx < 0)
            {
                /* Relax: nearest y above floor by epsilon (floating-point guard). */
                for (k = 0; k < sorted_count; ++k)
                {
                    if (CodexRoundEdgeIdAlreadyUsed(sorted[k].edge_id))
                    {
                        continue;
                    }
                    if (!CodexRoundCandidateGeomValid(&sorted[k]))
                    {
                        continue;
                    }
                    if (sorted[k].center_y <= y_floor + 1.0e-6)
                    {
                        continue;
                    }
                    idx = k;
                    break;
                }
            }
            if (idx >= 0 && ProSelectionCopy(sorted[idx].selection, &edge_refs[0]) == PRO_TK_NO_ERROR)
            {
                selected = 1;
                selected_idx = idx;
            }
        }
    }
    else if (selected <= 0 && round_role != NULL && strcmp(round_role, "secondary") == 0)
    {
        int idx = -1;
        int k;
        int y0_pool_count = 0;
        int same_xz_count = 0;
        const double y0_tol_hard = 1.0e-3;
        const double center_tol = 1.0e-3;
        const double radius_tol = 1.0e-4;
        double best_r = -1.0;

        if (!g_round_primary_geom_valid)
        {
            CodexAppendDebugFile("round_secondary_rule=primary_geom_missing");
        }

        for (k = 0; k < sorted_count; ++k)
        {
            if (CodexRoundEdgeIdAlreadyUsed(sorted[k].edge_id))
            {
                continue;
            }
            if (CodexRoundCurveAlreadyUsed(&sorted[k]))
            {
                continue;
            }
            if (!CodexRoundCandidateGeomValid(&sorted[k]))
            {
                continue;
            }
            /* Hard pool A: only y==0 candidates are eligible for secondary. */
            if (fabs(sorted[k].center_y) > y0_tol_hard)
            {
                continue;
            }
            y0_pool_count++;
            if (!g_round_primary_geom_valid)
            {
                continue;
            }
            if (fabs(sorted[k].center_x - g_round_primary_center_x) > center_tol) continue;
            if (fabs(sorted[k].center_z - g_round_primary_center_z) > center_tol) continue;
            same_xz_count++;
            if (sorted[k].radius <= g_round_primary_radius + radius_tol) continue;
            if (sorted[k].radius > best_r)
            {
                best_r = sorted[k].radius;
                idx = k;
            }
        }

        {
            char secondary_rule_line[224];
            snprintf(
                secondary_rule_line,
                sizeof(secondary_rule_line),
                "round_secondary_rule=primary_center:(%.6f,%.6f,%.6f);primary_radius:%.6f;y0_pool:%d;same_xz:%d;y0_tol_hard:%.6f;picked_idx:%d;picked_radius:%.6f",
                g_round_primary_center_x,
                g_round_primary_center_y,
                g_round_primary_center_z,
                g_round_primary_radius,
                y0_pool_count,
                same_xz_count,
                y0_tol_hard,
                idx,
                best_r);
            CodexAppendDebugFile(secondary_rule_line);
        }

        /* Final hard override before apply: recompute strict winner from scratch. */
        {
            int forced_idx = -1;
            double forced_best_r = -1.0;
            for (k = 0; k < sorted_count; ++k)
            {
                if (CodexRoundEdgeIdAlreadyUsed(sorted[k].edge_id)) continue;
                if (!CodexRoundCandidateGeomValid(&sorted[k])) continue;
                if (fabs(sorted[k].center_y) > y0_tol_hard) continue;
                if (!g_round_primary_geom_valid) continue;
                if (fabs(sorted[k].center_x - g_round_primary_center_x) > center_tol) continue;
                if (fabs(sorted[k].center_z - g_round_primary_center_z) > center_tol) continue;
                if (sorted[k].radius <= g_round_primary_radius + radius_tol) continue;
                if (sorted[k].radius > forced_best_r)
                {
                    forced_best_r = sorted[k].radius;
                    forced_idx = k;
                }
            }
            idx = forced_idx;
            best_r = forced_best_r;
        }

        if (idx >= 0 && max_edges > 0)
        {
            if (ProSelectionCopy(sorted[idx].selection, &edge_refs[0]) == PRO_TK_NO_ERROR)
            {
                char accepted_line[224];
                snprintf(
                    accepted_line,
                    sizeof(accepted_line),
                    "round_secondary_match=edge_id:%d;center:(%.6f,%.6f,%.6f);radius:%.6f",
                    sorted[idx].edge_id,
                    sorted[idx].center_x,
                    sorted[idx].center_y,
                    sorted[idx].center_z,
                    sorted[idx].radius);
                CodexAppendDebugFile(accepted_line);
                selected = 1;
                selected_idx = idx;
            }
        }
    }
    else if (selected <= 0 && round_role != NULL && strcmp(round_role, "primary") == 0)
    {
        double best_r = 1.0e100;
        double highest_y = -1.0e100;
        int best_idx = -1;
        int k;
        for (k = 0; k < sorted_count; ++k)
        {
            if (sorted[k].center_y > highest_y)
            {
                highest_y = sorted[k].center_y;
            }
        }
        for (k = 0; k < y0_count; ++k)
        {
            int cand = y0_indices[k];
            if (CodexRoundEdgeIdAlreadyUsed(sorted[cand].edge_id))
            {
                continue;
            }
            if (!CodexRoundCandidateGeomValid(&sorted[cand]))
            {
                continue;
            }
            /* Primary must not land on the highest-Y plane arc. */
            if (sorted[cand].center_y >= highest_y - y_zero_tol)
            {
                continue;
            }
            if (sorted[cand].radius < best_r)
            {
                best_r = sorted[cand].radius;
                best_idx = cand;
            }
        }
        if (best_idx < 0)
        {
            /* Fallback only if y0-plane candidates are unavailable. */
            for (k = 0; k < sorted_count; ++k)
            {
                if (CodexRoundEdgeIdAlreadyUsed(sorted[k].edge_id))
                {
                    continue;
                }
                if (!CodexRoundCandidateGeomValid(&sorted[k]))
                {
                    continue;
                }
                if (sorted[k].radius < best_r)
                {
                    best_r = sorted[k].radius;
                    best_idx = k;
                }
            }
        }
        if (best_idx >= 0 && max_edges > 0)
        {
            if (ProSelectionCopy(sorted[best_idx].selection, &edge_refs[0]) == PRO_TK_NO_ERROR)
            {
                selected = 1;
                selected_idx = best_idx;
            }
        }
    }
    else
    {
        (void)target_radius;
    }

    if (selected <= 0 && (round_role != NULL) &&
        (strcmp(round_role, "secondary") == 0 || strcmp(round_role, "tertiary") == 0))
    {
        int k;
        for (k = 0; k < sorted_count; ++k)
        {
            if (CodexRoundEdgeIdAlreadyUsed(sorted[k].edge_id))
            {
                continue;
            }
            if (!CodexRoundCandidateGeomValid(&sorted[k]))
            {
                continue;
            }
            if (ProSelectionCopy(sorted[k].selection, &edge_refs[0]) == PRO_TK_NO_ERROR)
            {
                selected = 1;
                selected_idx = k;
                break;
            }
        }
    }

    if (selected > 0)
    {
        char line[160];
        if (selected_idx >= 0 && selected_idx < sorted_count)
        {
            snprintf(
                line,
                sizeof(line),
                "round_role_pick=role:%s;edge_id:%d;center_y:%.6f;edge_radius:%.6f;target_radius:%.6f;y0_tol:%.6f;y0_count:%d",
                (round_role != NULL && round_role[0] != '\0') ? round_role : "(none)",
                sorted[selected_idx].edge_id,
                sorted[selected_idx].center_y,
                sorted[selected_idx].radius,
                target_radius,
                y_zero_tol,
                y0_count);
            {
                char line_xyz[224];
                snprintf(
                    line_xyz,
                    sizeof(line_xyz),
                    "round_role_pick_xyz=role:%s;edge_id:%d;center:(%.6f,%.6f,%.6f);radius:%.6f;curve_type:%d",
                    (round_role != NULL && round_role[0] != '\0') ? round_role : "(none)",
                    sorted[selected_idx].edge_id,
                    sorted[selected_idx].center_x,
                    sorted[selected_idx].center_y,
                    sorted[selected_idx].center_z,
                    sorted[selected_idx].radius,
                    (int)sorted[selected_idx].curve_type);
                CodexAppendDebugFile(line_xyz);
            }
        }
        else
        {
            snprintf(
                line,
                sizeof(line),
                "round_role_pick=role:%s;edge_id:(unknown);target_radius:%.6f;y0_tol:%.6f;y0_count:%d",
                (round_role != NULL && round_role[0] != '\0') ? round_role : "(none)",
                target_radius,
                y_zero_tol,
                y0_count);
        }
        CodexAppendDebugFile(line);
        CodexRoundRememberSelectedCandidate(
            &sorted[selected_idx],
            (round_role != NULL) ? round_role : "");
        {
            char plane_line[160];
            snprintf(
                plane_line,
                sizeof(plane_line),
                "round_y0_plane=idx:%d;y:%.6f;plane_tol:%.6f;plane_count:%d",
                y0_plane_idx,
                y0_plane_y,
                y_plane_tol,
                plane_count);
            CodexAppendDebugFile(plane_line);
        }
        *edge_count = selected;
        status = PRO_TK_NO_ERROR;
    }
    else
    {
        status = PRO_TK_E_NOT_FOUND;
    }

    for (i = 0; i < context.candidate_count; ++i)
    {
        if (context.candidates[i].selection != NULL)
        {
            ProSelectionFree(&context.candidates[i].selection);
        }
    }
    if (bodies != NULL)
    {
        ProArrayFree((ProArray *)&bodies);
    }
    return status;
}

static ProError CodexCollectAnyEdgesAcrossSolid(
    ProSolid solid,
    ProSelection edge_refs[],
    int max_edges,
    int *edge_count)
{
    ProError status;
    ProSolidBody *bodies = NULL;
    int body_count = 0;
    int body_index;
    int i;
    int selected = 0;
    CodexEdgeReferenceContext context;
    char line[128];

    if (edge_refs == NULL || edge_count == NULL || max_edges <= 0)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *edge_count = 0;
    for (i = 0; i < max_edges; ++i)
    {
        edge_refs[i] = NULL;
    }

    memset(&context, 0, sizeof(context));
    context.solid = solid;

    status = ProSolidBodiesCollect(solid, &bodies);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArraySizeGet((ProArray)bodies, &body_count);
    }

    if (status == PRO_TK_NO_ERROR)
    {
        for (body_index = 0; body_index < body_count; ++body_index)
        {
            status = ProSolidBodySurfaceVisit(&bodies[body_index], CodexVisitAnySurfaceCollectEdges, &context);
            if (status == PRO_TK_E_NOT_FOUND)
            {
                status = PRO_TK_NO_ERROR;
                continue;
            }
            if (status != PRO_TK_NO_ERROR)
            {
                break;
            }
        }
    }

    snprintf(line, sizeof(line), "stage=round_any_edge_pool; count=%d", context.count);
    CodexAppendDebugFile(line);

    if (status == PRO_TK_NO_ERROR)
    {
        for (i = 0; i < context.count && selected < max_edges; ++i)
        {
            status = ProSelectionCopy(context.selections[i], &edge_refs[selected]);
            if (status != PRO_TK_NO_ERROR)
            {
                break;
            }
            ++selected;
        }
    }

    if (status == PRO_TK_NO_ERROR)
    {
        *edge_count = selected;
        if (selected <= 0)
        {
            status = PRO_TK_E_NOT_FOUND;
        }
    }

    CodexFreeEdgeReferenceContext(&context);
    if (bodies != NULL)
    {
        ProArrayFree((ProArray *)&bodies);
    }
    return status;
}

static void CodexFreeEdgeReferenceContext(CodexEdgeReferenceContext *context)
{
    int i;

    if (context == NULL)
    {
        return;
    }

    for (i = 0; i < context->count; ++i)
    {
        if (context->selections[i] != NULL)
        {
            ProSelectionFree(&context->selections[i]);
        }
    }

    context->count = 0;
}

static ProError CodexFindTwoOrthogonalEdgeSelectionsOnSurface(
    ProSolid solid,
    ProSurface surface,
    ProSelection *edge_sel_1,
    ProSelection *edge_sel_2)
{
    ProError status;
    CodexEdgeReferenceContext context;
    int i;
    int j;
    int best_i = -1;
    int best_j = -1;
    double best_score = -1.0;

    if (edge_sel_1 == NULL || edge_sel_2 == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *edge_sel_1 = NULL;
    *edge_sel_2 = NULL;

    status = CodexCollectLineEdgeSelectionsOnSurface(solid, surface, &context);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    for (i = 0; i < context.count; ++i)
    {
        for (j = i + 1; j < context.count; ++j)
        {
            double dot = fabs(
                context.directions[i][0] * context.directions[j][0] +
                context.directions[i][1] * context.directions[j][1] +
                context.directions[i][2] * context.directions[j][2]);
            if (dot < 0.15)
            {
                double score = context.lengths[i] + context.lengths[j];
                if (score > best_score)
                {
                    best_score = score;
                    best_i = i;
                    best_j = j;
                }
            }
        }
    }

    if (best_i < 0 || best_j < 0)
    {
        CodexFreeEdgeReferenceContext(&context);
        return PRO_TK_E_NOT_FOUND;
    }

    status = ProSelectionCopy(context.selections[best_i], edge_sel_1);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProSelectionCopy(context.selections[best_j], edge_sel_2);
    }

    CodexFreeEdgeReferenceContext(&context);
    return status;
}

static ProError CodexChooseOrthogonalEdgeSelectionsFromContext(
    CodexEdgeReferenceContext *context,
    ProSelection *edge_sel_1,
    ProSelection *edge_sel_2)
{
    int i;
    int j;
    int best_i = -1;
    int best_j = -1;
    double best_score = -1.0;
    ProError status;

    if (context == NULL || edge_sel_1 == NULL || edge_sel_2 == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *edge_sel_1 = NULL;
    *edge_sel_2 = NULL;

    for (i = 0; i < context->count; ++i)
    {
        for (j = i + 1; j < context->count; ++j)
        {
            double dot = fabs(
                context->directions[i][0] * context->directions[j][0] +
                context->directions[i][1] * context->directions[j][1] +
                context->directions[i][2] * context->directions[j][2]);
            if (dot < 0.20)
            {
                double score = context->lengths[i] + context->lengths[j];
                if (score > best_score)
                {
                    best_score = score;
                    best_i = i;
                    best_j = j;
                }
            }
        }
    }

    if (best_i < 0 || best_j < 0)
    {
        return PRO_TK_E_NOT_FOUND;
    }

    status = ProSelectionCopy(context->selections[best_i], edge_sel_1);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProSelectionCopy(context->selections[best_j], edge_sel_2);
    }

    return status;
}

static ProError CodexCollectPrimaryRoundEdgeSelections(
    ProSolid solid,
    ProSelection edge_refs[],
    int max_edges,
    int *edge_count)
{
    ProError status;
    ProSolidBody *bodies = NULL;
    int body_count = 0;
    int body_index = 0;
    CodexEdgeReferenceContext all_context;
    int order[64];
    int selected_idx[64];
    int i;
    int j;
    int selected = 0;
    double global_min_z = 0.0;
    int have_global_min_z = 0;
    char line[128];

    if (edge_refs == NULL || edge_count == NULL || max_edges <= 0)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *edge_count = 0;
    if (max_edges > (int)(sizeof(order) / sizeof(order[0])))
    {
        max_edges = (int)(sizeof(order) / sizeof(order[0]));
    }

    for (i = 0; i < max_edges; ++i)
    {
        edge_refs[i] = NULL;
        selected_idx[i] = -1;
    }

    memset(&all_context, 0, sizeof(all_context));
    all_context.solid = solid;

    status = ProSolidBodiesCollect(solid, &bodies);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArraySizeGet((ProArray)bodies, &body_count);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        for (body_index = 0; body_index < body_count; ++body_index)
        {
            status = ProSolidBodySurfaceVisit(&bodies[body_index], CodexVisitPlaneSurfaceCollectEdges, &all_context);
            if (status == PRO_TK_E_NOT_FOUND)
            {
                status = PRO_TK_NO_ERROR;
                continue;
            }
            if (status != PRO_TK_NO_ERROR)
            {
                break;
            }
        }
    }

    snprintf(line, sizeof(line), "stage=round_collect_all_planar_edges; count=%d", all_context.count);
    CodexAppendDebugFile(line);

    if (status == PRO_TK_NO_ERROR)
    {
        for (i = 0; i < all_context.count; ++i)
        {
            order[i] = i;
            if (!have_global_min_z || all_context.min_z[i] < global_min_z)
            {
                global_min_z = all_context.min_z[i];
                have_global_min_z = 1;
            }
        }

        for (i = 0; i < all_context.count; ++i)
        {
            for (j = i + 1; j < all_context.count; ++j)
            {
                int left = order[i];
                int right = order[j];
                double left_score = all_context.lengths[left] + (all_context.centers[left][2] * 0.25);
                double right_score = all_context.lengths[right] + (all_context.centers[right][2] * 0.25);
                if (right_score > left_score)
                {
                    int temp = order[i];
                    order[i] = order[j];
                    order[j] = temp;
                }
            }
        }

        for (i = 0; i < all_context.count && selected < max_edges; ++i)
        {
            int idx = order[i];
            int duplicate = 0;

            if (have_global_min_z && all_context.max_z[idx] <= global_min_z + 1e-4)
            {
                continue;
            }

            if (all_context.lengths[idx] <= 1e-6)
            {
                continue;
            }

            for (j = 0; j < selected; ++j)
            {
                int prev = selected_idx[j];
                double ddx;
                double ddy;
                double ddz;
                double dot;
                if (prev < 0)
                {
                    continue;
                }
                ddx = all_context.centers[idx][0] - all_context.centers[prev][0];
                ddy = all_context.centers[idx][1] - all_context.centers[prev][1];
                ddz = all_context.centers[idx][2] - all_context.centers[prev][2];
                dot =
                    fabs(all_context.directions[idx][0] * all_context.directions[prev][0] +
                         all_context.directions[idx][1] * all_context.directions[prev][1] +
                         all_context.directions[idx][2] * all_context.directions[prev][2]);
                if ((ddx * ddx + ddy * ddy + ddz * ddz) <= 1e-6 && dot > 0.98)
                {
                    duplicate = 1;
                    break;
                }
            }

            if (duplicate)
            {
                continue;
            }

            status = ProSelectionCopy(all_context.selections[idx], &edge_refs[selected]);
            if (status != PRO_TK_NO_ERROR)
            {
                break;
            }

            selected_idx[selected] = idx;
            ++selected;
        }
    }

    if ((status == PRO_TK_NO_ERROR || status == PRO_TK_E_NOT_FOUND) && selected <= 0)
    {
        ProError fallback_status = CodexCollectLongestLineEdgesAcrossSolid(solid, edge_refs, max_edges, &selected);
        if (fallback_status == PRO_TK_NO_ERROR)
        {
            CodexAppendDebugFile("stage=round_use_global_longest_edges_fallback");
            status = PRO_TK_NO_ERROR;
        }
        else
        {
            status = fallback_status;
        }
    }
    if ((status == PRO_TK_NO_ERROR || status == PRO_TK_E_NOT_FOUND) && selected <= 0)
    {
        ProError any_fallback_status = CodexCollectAnyEdgesAcrossSolid(solid, edge_refs, max_edges, &selected);
        if (any_fallback_status == PRO_TK_NO_ERROR)
        {
            CodexAppendDebugFile("stage=round_use_any_edges_fallback");
            status = PRO_TK_NO_ERROR;
        }
        else
        {
            status = any_fallback_status;
        }
    }

    if (status == PRO_TK_NO_ERROR)
    {
        snprintf(line, sizeof(line), "stage=round_collect_non_bottom_edges; count=%d", selected);
        CodexAppendDebugFile(line);
        *edge_count = selected;
        if (selected <= 0)
        {
            status = PRO_TK_E_NOT_FOUND;
        }
    }

    CodexFreeEdgeReferenceContext(&all_context);
    if (bodies != NULL)
    {
        ProArrayFree((ProArray *)&bodies);
    }
    return status;
}

static ProError CodexCreatePrimaryRoundEdges(
    ProSolid solid,
    double radius,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection edge_refs[24] = {NULL};
    int edge_count = 0;
    ProCollection collection = NULL;
    ProCrvcollinstr instr = NULL;
    ProReference reference = NULL;
    ProModelitem model_item;
    ProFeature created_feature;
    ProFeatureCreateOptions *opts = NULL;
    ProElement feat_tree = NULL;
    ProElement elem_feature_type = NULL;
    ProElement elem_feature_name = NULL;
    ProElement elem_sets = NULL;
    ProElement elem_set = NULL;
    ProElement elem_shape_options = NULL;
    ProElement elem_variable_radius = NULL;
    ProElement elem_compound_conic = NULL;
    ProElement elem_conic_type = NULL;
    ProElement elem_reference_type = NULL;
    ProElement elem_references = NULL;
    ProElement elem_curve_collection = NULL;
    ProElement elem_compound_spine = NULL;
    ProElement elem_ball_spine = NULL;
    ProElement elem_auto_continue = NULL;
    ProElement elem_compound_ext_options = NULL;
    ProElement elem_auto_blend = NULL;
    ProElement elem_radii = NULL;
    ProElement elem_radius = NULL;
    ProElement elem_leg1 = NULL;
    ProElement elem_leg_type = NULL;
    ProElement elem_leg_value = NULL;
    ProElement elem_attach_type = NULL;
    ProElement elem_transitions = NULL;
    ProName wide_name;
    char last_step[192] = "";
    int i;
    int seed_count = 0;

    memset(&errors, 0, sizeof(errors));
    memset(&created_feature, 0, sizeof(created_feature));
    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }

    CodexAppendDebugFile("mode=primary_round_edges");

    if (g_round_role_hint[0] != '\0')
    {
        status = CodexCollectRoundEdgeSelectionsByRole(solid, g_round_role_hint, radius, edge_refs, 24, &edge_count);
        if (status == PRO_TK_NO_ERROR)
        {
            CodexAppendDebugFile("stage=round_use_role_rule_selection");
        }
        else
        {
            CodexAppendDebugFile("stage=round_role_rule_selection_required_no_fallback");
        }
    }
    else
    {
        CodexAppendDebugFile("stage=round_role_missing_use_default_primary_rule");
        status = CodexCollectRoundEdgeSelectionsByRole(solid, "primary", radius, edge_refs, 24, &edge_count);
    }
    CodexDebugStepStatusLine("round_collect_primary_edges", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("round_collect_missing_edges_build_placeholder_feature=1");
        edge_count = 0;
        status = PRO_TK_NO_ERROR;
    }

    {
        char line[96];
        snprintf(line, sizeof(line), "round_edge_count=%d", edge_count);
        CodexAppendDebugFile(line);
    }
    seed_count = edge_count;
    if (seed_count > 3)
    {
        seed_count = 3;
    }
    {
        char line[96];
        snprintf(line, sizeof(line), "round_seed_edge_count=%d", seed_count);
        CodexAppendDebugFile(line);
    }

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &feat_tree);
    CodexDebugStepStatusLine("round_alloc_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_ROUND, &elem_feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(feat_tree, NULL, elem_feature_type);
    CodexDebugStepStatusLine("round_set_feature_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_FEATURE_NAME, &elem_feature_name);
    if (status == PRO_TK_NO_ERROR)
    {
        ProStringToWstring(wide_name, "CODEX_ROUND");
        status = ProElementWstringSet(elem_feature_name, wide_name);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(feat_tree, NULL, elem_feature_name);
    CodexDebugStepStatusLine("round_set_feature_name", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_RNDCH_SETS, &elem_sets);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(feat_tree, NULL, elem_sets);
    CodexDebugStepStatusLine("round_add_sets", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_RNDCH_SET, &elem_set);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_sets, NULL, elem_set);
    CodexDebugStepStatusLine("round_add_set", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_RNDCH_SHAPE_OPTIONS, PRO_ROUND_TYPE_CONSTANT, &elem_shape_options);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_set, NULL, elem_shape_options);
    CodexDebugStepStatusLine("round_set_shape", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_RNDCH_VARIABLE_RADIUS, 0, &elem_variable_radius);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_set, NULL, elem_variable_radius);
    CodexDebugStepStatusLine("round_set_variable_radius", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_RNDCH_COMPOUND_CONIC, &elem_compound_conic);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_set, NULL, elem_compound_conic);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_RNDCH_CONIC_TYPE, PRO_ROUND_CONIC_DISABLE, &elem_conic_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_compound_conic, NULL, elem_conic_type);
    CodexDebugStepStatusLine("round_set_conic", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_RNDCH_REFERENCES, &elem_references);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_set, NULL, elem_references);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_RNDCH_REFERENCE_TYPE, PRO_ROUND_REF_EDGE, &elem_reference_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_references, NULL, elem_reference_type);
    CodexDebugStepStatusLine("round_add_references", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    if (seed_count > 0)
    {
        status = ProElementAlloc(PRO_E_STD_CURVE_COLLECTION_APPL, &elem_curve_collection);
        CodexDebugStepStatusLine("round_alloc_curve_collection_element", status, last_step, sizeof(last_step));
        if (status == PRO_TK_NO_ERROR) status = ProCrvcollectionAlloc(&collection);
        CodexDebugStepStatusLine("round_alloc_curve_collection", status, last_step, sizeof(last_step));
        for (i = 0; status == PRO_TK_NO_ERROR && i < seed_count; ++i)
        {
            status = ProCrvcollinstrAlloc(PRO_CURVCOLL_ADD_ONE_INSTR, &instr);
            CodexDebugStepStatusLine("round_alloc_curve_instr", status, last_step, sizeof(last_step));
            if (status == PRO_TK_NO_ERROR) status = ProSelectionToReference(edge_refs[i], &reference);
            CodexDebugStepStatusLine("round_edge_sel_to_ref", status, last_step, sizeof(last_step));
            if (status == PRO_TK_NO_ERROR) status = ProCrvcollinstrReferenceAdd(instr, reference);
            CodexDebugStepStatusLine("round_instr_add_ref", status, last_step, sizeof(last_step));
            if (status == PRO_TK_NO_ERROR) status = ProCrvcollectionInstructionAdd(collection, instr);
            CodexDebugStepStatusLine("round_collection_add_instr", status, last_step, sizeof(last_step));
            reference = NULL;
            instr = NULL;
        }
        /* Intentionally avoid tangent-chain expansion: each role targets a single explicit edge. */
        if (status == PRO_TK_NO_ERROR) status = ProElementCollectionSet(elem_curve_collection, collection);
        CodexDebugStepStatusLine("round_element_set_collection", status, last_step, sizeof(last_step));
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_references, NULL, elem_curve_collection);
        CodexDebugStepStatusLine("round_build_curve_collection", status, last_step, sizeof(last_step));
        if (status != PRO_TK_NO_ERROR) goto cleanup;
    }
    else
    {
        CodexAppendDebugFile("round_build_curve_collection_skipped_seed_count_0");
    }

    status = ProElementAlloc(PRO_E_RNDCH_COMPOUND_SPINE, &elem_compound_spine);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_set, NULL, elem_compound_spine);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_RNDCH_BALL_SPINE, PRO_ROUND_ROLLING_BALL, &elem_ball_spine);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_compound_spine, NULL, elem_ball_spine);
    CodexDebugStepStatusLine("round_set_spine", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_RNDCH_AUTO_CONTINUE, PRO_ROUND_AUTO_CONT_DISABLE, &elem_auto_continue);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_set, NULL, elem_auto_continue);
    CodexDebugStepStatusLine("round_set_auto_continue", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_RNDCH_COMPOUND_EXT_OPTIONS, &elem_compound_ext_options);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_set, NULL, elem_compound_ext_options);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_RNDCH_AUTO_BLEND, 0, &elem_auto_blend);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_compound_ext_options, NULL, elem_auto_blend);
    CodexDebugStepStatusLine("round_set_ext_options", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_RNDCH_RADII, &elem_radii);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_set, NULL, elem_radii);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_RNDCH_RADIUS, &elem_radius);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_radii, NULL, elem_radius);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_RNDCH_LEG1, &elem_leg1);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_radius, NULL, elem_leg1);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_RNDCH_LEG_TYPE, PRO_ROUND_RADIUS_TYPE_VALUE, &elem_leg_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_leg1, NULL, elem_leg_type);
    if (status == PRO_TK_NO_ERROR)
    {
        double safe_radius = radius > 0.0 ? radius : 1.0;
        status = CodexElementDouble(PRO_E_RNDCH_LEG_VALUE, safe_radius, &elem_leg_value);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_leg1, NULL, elem_leg_value);
    CodexDebugStepStatusLine("round_set_radius", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_RNDCH_ATTACH_TYPE, PRO_ROUND_ATTACHED, &elem_attach_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(feat_tree, NULL, elem_attach_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_RNDCH_TRANSITIONS, &elem_transitions);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(feat_tree, NULL, elem_transitions);
    CodexDebugStepStatusLine("round_set_attach_and_transitions", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    CodexDebugStepStatusLine("round_prepare_create", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureWithoptionsCreate(model_sel, feat_tree, opts, PRO_REGEN_NO_FLAGS, &created_feature, &errors);
    CodexDebugStepStatusLine("round_create_attempt", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("round_feature_created=1");
    }

cleanup:
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", last_step[0] != '\0' ? last_step : "; no debug generated");
    }
    if (reference != NULL) ProReferenceFree(&reference);
    if (instr != NULL) ProCrvcollinstrFree(instr);
    if (collection != NULL) ProCollectionFree(&collection);
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (feat_tree != NULL) ProElementFree(&feat_tree);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    for (i = 0; i < 24; ++i)
    {
        if (edge_refs[i] != NULL) ProSelectionFree(&edge_refs[i]);
    }
    return status;
}

static ProError CodexVisitLargestPlaneSurfaceCandidate(
    ProSurface surface,
    ProError status,
    ProAppData app_data)
{
    CodexLargestPlaneSurfaceContext *context = (CodexLargestPlaneSurfaceContext *)app_data;
    ProSrftype surface_type;
    CodexEdgeReferenceContext edge_context;
    int i;
    int j;
    int best_i = -1;
    int best_j = -1;
    double best_score = -1.0;
    ProModelitem surface_item;
    ProSelection surface_sel = NULL;
    ProSelection edge1 = NULL;
    ProSelection edge2 = NULL;

    if (status != PRO_TK_NO_ERROR || context == NULL)
    {
        return status;
    }

    status = ProSurfaceTypeGet(surface, &surface_type);
    if (status != PRO_TK_NO_ERROR || surface_type != PRO_SRF_PLANE)
    {
        return PRO_TK_NO_ERROR;
    }

    status = CodexCollectLineEdgeSelectionsOnSurface(context->solid, surface, &edge_context);
    if (status != PRO_TK_NO_ERROR)
    {
        return PRO_TK_NO_ERROR;
    }

    for (i = 0; i < edge_context.count; ++i)
    {
        for (j = i + 1; j < edge_context.count; ++j)
        {
            double dot = fabs(
                edge_context.directions[i][0] * edge_context.directions[j][0] +
                edge_context.directions[i][1] * edge_context.directions[j][1] +
                edge_context.directions[i][2] * edge_context.directions[j][2]);
            if (dot < 0.15)
            {
                double score = edge_context.lengths[i] * edge_context.lengths[j];
                if (score > best_score)
                {
                    best_score = score;
                    best_i = i;
                    best_j = j;
                }
            }
        }
    }

    if (best_i < 0 || best_j < 0)
    {
        CodexFreeEdgeReferenceContext(&edge_context);
        return PRO_TK_NO_ERROR;
    }

    if (!context->found || best_score > context->best_score)
    {
        if (ProSurfaceToGeomitem(context->solid, surface, &surface_item) == PRO_TK_NO_ERROR &&
            ProSelectionAlloc(NULL, &surface_item, &surface_sel) == PRO_TK_NO_ERROR &&
            ProSelectionCopy(edge_context.selections[best_i], &edge1) == PRO_TK_NO_ERROR &&
            ProSelectionCopy(edge_context.selections[best_j], &edge2) == PRO_TK_NO_ERROR)
        {
            if (context->surface_selection != NULL) ProSelectionFree(&context->surface_selection);
            if (context->edge_refs[0] != NULL) ProSelectionFree(&context->edge_refs[0]);
            if (context->edge_refs[1] != NULL) ProSelectionFree(&context->edge_refs[1]);
            context->surface_selection = surface_sel;
            context->edge_refs[0] = edge1;
            context->edge_refs[1] = edge2;
            context->best_score = best_score;
            context->found = 1;
            surface_sel = NULL;
            edge1 = NULL;
            edge2 = NULL;
        }
    }

    if (surface_sel != NULL) ProSelectionFree(&surface_sel);
    if (edge1 != NULL) ProSelectionFree(&edge1);
    if (edge2 != NULL) ProSelectionFree(&edge2);
    CodexFreeEdgeReferenceContext(&edge_context);
    return PRO_TK_NO_ERROR;
}

static ProError CodexFindLargestPlanarSurfaceAndEdges(
    ProSolid solid,
    ProSelection *surface_sel,
    ProSelection *edge_sel_1,
    ProSelection *edge_sel_2)
{
    ProError status = PRO_TK_E_NOT_FOUND;
    ProSolidBody *bodies = NULL;
    int body_count = 0;
    int body_index;
    CodexLargestPlaneSurfaceContext context;

    if (surface_sel == NULL || edge_sel_1 == NULL || edge_sel_2 == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *surface_sel = NULL;
    *edge_sel_1 = NULL;
    *edge_sel_2 = NULL;
    memset(&context, 0, sizeof(context));
    context.solid = solid;
    context.best_score = -1.0;

    status = ProSolidBodiesCollect(solid, &bodies);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArraySizeGet((ProArray)bodies, &body_count);
    }

    if (status == PRO_TK_NO_ERROR)
    {
        for (body_index = 0; body_index < body_count; ++body_index)
        {
            status = ProSolidBodySurfaceVisit(&bodies[body_index], CodexVisitLargestPlaneSurfaceCandidate, &context);
            if (status != PRO_TK_NO_ERROR && status != PRO_TK_GENERAL_ERROR)
            {
                break;
            }
            status = PRO_TK_NO_ERROR;
        }
    }

    if (bodies != NULL)
    {
        ProArrayFree((ProArray *)&bodies);
    }

    if (!context.found)
    {
        return PRO_TK_E_NOT_FOUND;
    }

    *surface_sel = context.surface_selection;
    *edge_sel_1 = context.edge_refs[0];
    *edge_sel_2 = context.edge_refs[1];
    CodexAppendDebugFile("stage=largest_plane_surface_selected");
    return PRO_TK_NO_ERROR;
}

static ProError CodexCountPlanarSurfaces(
    ProSolid solid,
    int *plane_count)
{
    ProError status;
    ProSolidBody *bodies = NULL;
    int body_count = 0;
    int body_index;
    CodexPlaneCountContext context;

    if (plane_count == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *plane_count = 0;
    memset(&context, 0, sizeof(context));

    status = ProSolidBodiesCollect(solid, &bodies);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArraySizeGet((ProArray)bodies, &body_count);
    }

    if (status == PRO_TK_NO_ERROR)
    {
        for (body_index = 0; body_index < body_count; ++body_index)
        {
            status = ProSolidBodySurfaceVisit(&bodies[body_index], CodexVisitCountPlaneSurface, &context);
            if (status != PRO_TK_NO_ERROR)
            {
                break;
            }
        }
    }

    if (bodies != NULL)
    {
        ProArrayFree((ProArray *)&bodies);
    }

    if (status == PRO_TK_NO_ERROR)
    {
        *plane_count = context.plane_count;
    }

    return status;
}

static ProError CodexVisitProjectionSurfaceCandidate(
    ProSurface surface,
    ProError status,
    ProAppData app_data)
{
    CodexProjectionSurfaceContext *context = (CodexProjectionSurfaceContext *)app_data;
    ProSrftype surface_type;
    ProSelection edge1 = NULL;
    ProSelection edge2 = NULL;
    ProModelitem surface_item;
    ProSelection surface_sel = NULL;

    if (status != PRO_TK_NO_ERROR || context == NULL)
    {
        return status;
    }

    if (context->found)
    {
        return PRO_TK_GENERAL_ERROR;
    }

    status = ProSurfaceTypeGet(surface, &surface_type);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    if (surface_type != PRO_SRF_PLANE)
    {
        return PRO_TK_NO_ERROR;
    }

    status = CodexFindTwoOrthogonalEdgeSelectionsOnSurface(context->solid, surface, &edge1, &edge2);
    if (status != PRO_TK_NO_ERROR)
    {
        if (edge1 != NULL) ProSelectionFree(&edge1);
        if (edge2 != NULL) ProSelectionFree(&edge2);
        return PRO_TK_NO_ERROR;
    }

    status = ProSurfaceToGeomitem(context->solid, surface, &surface_item);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProSelectionAlloc(NULL, &surface_item, &surface_sel);
    }

    if (status != PRO_TK_NO_ERROR)
    {
        if (edge1 != NULL) ProSelectionFree(&edge1);
        if (edge2 != NULL) ProSelectionFree(&edge2);
        if (surface_sel != NULL) ProSelectionFree(&surface_sel);
        return PRO_TK_NO_ERROR;
    }

    context->surface_selection = surface_sel;
    context->edge_refs[0] = edge1;
    context->edge_refs[1] = edge2;
    context->found = 1;
    CodexAppendDebugFile("stage=projection_surface_candidate_selected");
    return PRO_TK_GENERAL_ERROR;
}

static ProError CodexFindProjectionSurfaceAndEdges(
    ProSolid solid,
    ProSelection *surface_sel,
    ProSelection *edge_sel_1,
    ProSelection *edge_sel_2)
{
    ProError status = PRO_TK_E_NOT_FOUND;
    ProSolidBody *bodies = NULL;
    int body_count = 0;
    int body_index;
    CodexProjectionSurfaceContext context;

    if (surface_sel == NULL || edge_sel_1 == NULL || edge_sel_2 == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *surface_sel = NULL;
    *edge_sel_1 = NULL;
    *edge_sel_2 = NULL;
    memset(&context, 0, sizeof(context));
    context.solid = solid;

    status = ProSolidBodiesCollect(solid, &bodies);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArraySizeGet((ProArray)bodies, &body_count);
    }

    if (status == PRO_TK_NO_ERROR)
    {
        for (body_index = 0; body_index < body_count && !context.found; ++body_index)
        {
            status = ProSolidBodySurfaceVisit(&bodies[body_index], CodexVisitProjectionSurfaceCandidate, &context);
            if (status != PRO_TK_NO_ERROR && status != PRO_TK_GENERAL_ERROR)
            {
                break;
            }
            status = PRO_TK_NO_ERROR;
        }
    }

    if (bodies != NULL)
    {
        ProArrayFree((ProArray *)&bodies);
    }

    if (!context.found)
    {
        return PRO_TK_E_NOT_FOUND;
    }

    *surface_sel = context.surface_selection;
    *edge_sel_1 = context.edge_refs[0];
    *edge_sel_2 = context.edge_refs[1];
    return PRO_TK_NO_ERROR;
}

static ProError CodexVisitPlaneSurfaceCollectEdges(
    ProSurface surface,
    ProError status,
    ProAppData app_data)
{
    CodexEdgeReferenceContext *context = (CodexEdgeReferenceContext *)app_data;
    ProSrftype surface_type;

    if (status != PRO_TK_NO_ERROR || context == NULL)
    {
        return status;
    }

    status = ProSurfaceTypeGet(surface, &surface_type);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    if (surface_type != PRO_SRF_PLANE)
    {
        return PRO_TK_NO_ERROR;
    }

    return CodexAppendLineEdgeSelectionsFromSurface(context->solid, surface, context);
}

static ProError CodexFindProjectionEdgesAcrossSolid(
    ProSolid solid,
    ProSelection *edge_sel_1,
    ProSelection *edge_sel_2)
{
    ProError status;
    ProSolidBody *bodies = NULL;
    int body_count = 0;
    int body_index;
    CodexEdgeReferenceContext context;
    char line[128];

    memset(&context, 0, sizeof(context));
    context.solid = solid;

    status = ProSolidBodiesCollect(solid, &bodies);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArraySizeGet((ProArray)bodies, &body_count);
    }

    if (status == PRO_TK_NO_ERROR)
    {
        for (body_index = 0; body_index < body_count; ++body_index)
        {
            status = ProSolidBodySurfaceVisit(&bodies[body_index], CodexVisitPlaneSurfaceCollectEdges, &context);
            if (status == PRO_TK_E_NOT_FOUND)
            {
                status = PRO_TK_NO_ERROR;
                continue;
            }
            if (status != PRO_TK_NO_ERROR)
            {
                break;
            }
        }
    }

    snprintf(line, sizeof(line), "stage=projection_global_edge_pool; count=%d", context.count);
    CodexAppendDebugFile(line);

    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexChooseOrthogonalEdgeSelectionsFromContext(&context, edge_sel_1, edge_sel_2);
    }

    CodexFreeEdgeReferenceContext(&context);
    if (bodies != NULL)
    {
        ProArrayFree((ProArray *)&bodies);
    }

    return status;
}

static ProError CodexFindLongestLineEdgeAcrossSolid(
    ProSolid solid,
    ProSelection *edge_sel)
{
    ProError status;
    ProSolidBody *bodies = NULL;
    int body_count = 0;
    int body_index;
    CodexEdgeReferenceContext context;
    int best_index = -1;
    double best_length = -1.0;
    char line[128];

    if (edge_sel == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *edge_sel = NULL;
    memset(&context, 0, sizeof(context));
    context.solid = solid;

    status = ProSolidBodiesCollect(solid, &bodies);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArraySizeGet((ProArray)bodies, &body_count);
    }

    if (status == PRO_TK_NO_ERROR)
    {
        for (body_index = 0; body_index < body_count; ++body_index)
        {
            status = ProSolidBodySurfaceVisit(&bodies[body_index], CodexVisitPlaneSurfaceCollectEdges, &context);
            if (status == PRO_TK_E_NOT_FOUND)
            {
                status = PRO_TK_NO_ERROR;
                continue;
            }
            if (status != PRO_TK_NO_ERROR)
            {
                break;
            }
        }
    }

    snprintf(line, sizeof(line), "stage=round_global_edge_pool; count=%d", context.count);
    CodexAppendDebugFile(line);

    if (status == PRO_TK_NO_ERROR)
    {
        int i;
        for (i = 0; i < context.count; ++i)
        {
            if (context.lengths[i] > best_length)
            {
                best_length = context.lengths[i];
                best_index = i;
            }
        }

        if (best_index < 0 && context.count > 0)
        {
            best_index = 0;
        }

        if (best_index >= 0)
        {
            snprintf(line, sizeof(line), "stage=round_longest_edge_selected; index=%d; length=%.3f", best_index, context.lengths[best_index]);
            CodexAppendDebugFile(line);
            status = ProSelectionCopy(context.selections[best_index], edge_sel);
        }
        else
        {
            status = PRO_TK_E_NOT_FOUND;
        }
    }

    CodexFreeEdgeReferenceContext(&context);
    if (bodies != NULL)
    {
        ProArrayFree((ProArray *)&bodies);
    }

    return status;
}

static ProError CodexCollectLongestLineEdgesAcrossSolid(
    ProSolid solid,
    ProSelection edge_refs[],
    int max_edges,
    int *edge_count)
{
    ProError status;
    ProSolidBody *bodies = NULL;
    int body_count = 0;
    int body_index;
    CodexEdgeReferenceContext context;
    int order[32];
    int i;
    int j;
    int selected = 0;
    char line[128];

    if (edge_refs == NULL || edge_count == NULL || max_edges <= 0)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *edge_count = 0;
    for (i = 0; i < max_edges; ++i)
    {
        edge_refs[i] = NULL;
    }

    memset(&context, 0, sizeof(context));
    context.solid = solid;

    status = ProSolidBodiesCollect(solid, &bodies);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArraySizeGet((ProArray)bodies, &body_count);
    }

    if (status == PRO_TK_NO_ERROR)
    {
        for (body_index = 0; body_index < body_count; ++body_index)
        {
            status = ProSolidBodySurfaceVisit(&bodies[body_index], CodexVisitPlaneSurfaceCollectEdges, &context);
            if (status == PRO_TK_E_NOT_FOUND)
            {
                status = PRO_TK_NO_ERROR;
                continue;
            }
            if (status != PRO_TK_NO_ERROR)
            {
                break;
            }
        }
    }

    snprintf(line, sizeof(line), "stage=round_global_edge_pool; count=%d", context.count);
    CodexAppendDebugFile(line);

    if (status == PRO_TK_NO_ERROR)
    {
        for (i = 0; i < context.count; ++i)
        {
            order[i] = i;
        }

        for (i = 0; i < context.count; ++i)
        {
            for (j = i + 1; j < context.count; ++j)
            {
                if (context.lengths[order[j]] > context.lengths[order[i]])
                {
                    int temp = order[i];
                    order[i] = order[j];
                    order[j] = temp;
                }
            }
        }

        for (i = 0; i < context.count && selected < max_edges; ++i)
        {
            status = ProSelectionCopy(context.selections[order[i]], &edge_refs[selected]);
            if (status != PRO_TK_NO_ERROR)
            {
                break;
            }

            snprintf(
                line,
                sizeof(line),
                "stage=round_global_edge_selected; slot=%d; source=%d; length=%.3f",
                selected,
                order[i],
                context.lengths[order[i]]);
            CodexAppendDebugFile(line);
            ++selected;
        }

        if (selected > 0 && status == PRO_TK_NO_ERROR)
        {
            *edge_count = selected;
        }
        else if (selected <= 0 && status == PRO_TK_NO_ERROR)
        {
            status = PRO_TK_E_NOT_FOUND;
        }
    }

    CodexFreeEdgeReferenceContext(&context);
    if (bodies != NULL)
    {
        ProArrayFree((ProArray *)&bodies);
    }

    return status;
}

static void CodexWriteModelAnalysisReport(
    const char *part_name,
    const CodexSolidGeoReport *report)
{
    FILE *file;

    if (report == NULL)
    {
        return;
    }

    file = fopen(CODEX_MODEL_ANALYSIS_FILE, "w");
    if (file == NULL)
    {
        return;
    }

    {
        char shape_guess[96];
        char appearance_summary[192];
        double shape_confidence = 0.45;
        double sx = report->overall_size[0];
        double sy = report->overall_size[1];
        double sz = report->overall_size[2];
        double max_dim = sx;
        double min_dim = sx;

        if (sy > max_dim) max_dim = sy;
        if (sz > max_dim) max_dim = sz;
        if (sy < min_dim) min_dim = sy;
        if (sz < min_dim) min_dim = sz;

        snprintf(shape_guess, sizeof(shape_guess), "generic_mechanical_part");
        snprintf(appearance_summary, sizeof(appearance_summary), "multi_feature solid with base + cuts/rounds");

        if (report->protrusion_feature_count >= 1 &&
            report->round_feature_count >= 2 &&
            report->cut_feature_count >= 2 &&
            report->overall_size[0] <= 3.5 &&
            report->overall_size[1] <= 3.5 &&
            report->overall_size[2] <= 8.0)
        {
            snprintf(shape_guess, sizeof(shape_guess), "screw_like_part");
            snprintf(appearance_summary, sizeof(appearance_summary), "small rotational-like screw body with head/slot cuts and edge rounds");
            shape_confidence = 0.82;
        }
        else if (min_dim > 0.0 && max_dim / min_dim > 8.0)
        {
            snprintf(shape_guess, sizeof(shape_guess), "long_shaft_or_pin_like");
            snprintf(appearance_summary, sizeof(appearance_summary), "slender elongated part with local features");
            shape_confidence = 0.70;
        }
        else if (report->cut_feature_count >= 2 && report->round_feature_count <= 1)
        {
            snprintf(shape_guess, sizeof(shape_guess), "slot_cut_prismatic_part");
            snprintf(appearance_summary, sizeof(appearance_summary), "prismatic base with multiple subtractive cuts");
            shape_confidence = 0.68;
        }

        fprintf(file, "mode=compact_analysis\n");
        fprintf(file, "part=%s\n", part_name != NULL ? part_name : "(unknown)");
        fprintf(file, "overall_size=%.3f,%.3f,%.3f\n", report->overall_size[0], report->overall_size[1], report->overall_size[2]);
        fprintf(file, "feature_counts=all:%d,protrusion:%d,cut:%d,round:%d,chamfer:%d,curve:%d\n",
            report->modeling_feature_count,
            report->protrusion_feature_count,
            report->cut_feature_count,
            report->round_feature_count,
            report->chamfer_feature_count,
            report->curve_feature_count);
        fprintf(
            file,
            "minimal_dimensions=lwh:%.3f,%.3f,%.3f;base:%s%.3f,%.3f,%.3f;cut:%s%.3f,%.3f,%.3f;hole:%s%.3f,%.3f;round:%s%.3f,%.3f\n",
            report->overall_size[0], report->overall_size[1], report->overall_size[2],
            report->base_dims_count > 0 ? "" : "n/a,",
            report->base_dims[0], report->base_dims[1], report->base_dims[2],
            report->cut_dims_count > 0 ? "" : "n/a,",
            report->cut_dims[0], report->cut_dims[1], report->cut_dims[2],
            report->hole_dims_count > 0 ? "" : "n/a,",
            report->hole_dims[0], report->hole_dims[1],
            report->round_dims_count > 0 ? "" : "n/a,",
            report->round_dims[0], report->round_dims[1]);
        fprintf(file, "shape_guess=%s\n", shape_guess);
        fprintf(file, "appearance_summary=%s\n", appearance_summary);
        fprintf(file, "shape_confidence=%.3f\n", shape_confidence);
        fprintf(file, "inferred_modeling_method=%s\n", report->inferred_modeling_method);
        fprintf(file, "learning_profile_file=%s\n", CODEX_MODEL_LEARNING_FILE);
        fprintf(file, "rebuild_signature_file=%s\n", CODEX_MODEL_REBUILD_FILE);
        fprintf(file, "rebuild_graph_file=%s\n", CODEX_REBUILD_GRAPH_FILE);
    }

    fclose(file);
}

static void CodexWriteModelRebuildSignature(
    const char *part_name,
    const CodexSolidGeoReport *report)
{
    FILE *file;

    if (report == NULL)
    {
        return;
    }

    file = fopen(CODEX_MODEL_REBUILD_FILE, "w");
    if (file == NULL)
    {
        return;
    }

    fprintf(file, "mode=rebuild_signature\n");
    fprintf(file, "part=%s\n", part_name != NULL ? part_name : "(unknown)");
    fprintf(file, "overall_size=%.3f,%.3f,%.3f\n", report->overall_size[0], report->overall_size[1], report->overall_size[2]);
    fprintf(file, "outline_min=%.3f,%.3f,%.3f\n", report->outline_min[0], report->outline_min[1], report->outline_min[2]);
    fprintf(file, "outline_max=%.3f,%.3f,%.3f\n", report->outline_max[0], report->outline_max[1], report->outline_max[2]);
    fprintf(file, "target_point=%.3f,%.3f,%.3f\n", report->target_point[0], report->target_point[1], report->target_point[2]);
    fprintf(file, "feature_counts=all:%d,protrusion:%d,cut:%d,hole:%d,round:%d,chamfer:%d,curve:%d\n",
        report->modeling_feature_count,
        report->protrusion_feature_count,
        report->cut_feature_count,
        report->hole_feature_count,
        report->round_feature_count,
        report->chamfer_feature_count,
        report->curve_feature_count);
    fprintf(file, "sketch_signature=feature:%d,closed:%d,setup:%d,entities:%d\n",
        report->sketch_feature_count,
        report->sketch_closed_loop_feature_count,
        report->sketch_setup_plane_feature_count,
        report->sketch_total_entity_count);
    fprintf(file, "dimension_observed_count=%d\n", report->dimension_observed_count);
    fprintf(file, "base_dims=%s%.3f,%.3f,%.3f\n",
        report->base_dims_count > 0 ? "" : "n/a,",
        report->base_dims[0], report->base_dims[1], report->base_dims[2]);
    fprintf(file, "cut_dims=%s%.3f,%.3f,%.3f\n",
        report->cut_dims_count > 0 ? "" : "n/a,",
        report->cut_dims[0], report->cut_dims[1], report->cut_dims[2]);
    fprintf(file, "hole_dims=%s%.3f,%.3f\n",
        report->hole_dims_count > 0 ? "" : "n/a,",
        report->hole_dims[0], report->hole_dims[1]);
    fprintf(file, "round_dims=%s%.3f,%.3f\n",
        report->round_dims_count > 0 ? "" : "n/a,",
        report->round_dims[0], report->round_dims[1]);
    fprintf(file, "inferred_modeling_method=%s\n", report->inferred_modeling_method);
    fprintf(file, "inferred_feature_chain=%s\n", report->inferred_feature_chain);
    fprintf(file, "feature_parameter_chain=%s\n", report->feature_parameter_chain);
    fclose(file);
}

static void CodexWriteRebuildActionsPreview(
    const char *part_name,
    const CodexSolidGeoReport *report)
{
    FILE *file;
    char rebuild_name[128];
    double diameter;
    double height;
    double slot_width = 0.0;
    double slot_length = 0.0;
    double slot2_width = 0.0;
    double slot2_length = 0.0;
    double round_radius = 0.0;
    double round2_radius = 0.0;

    if (report == NULL)
    {
        return;
    }

    file = fopen(CODEX_REBUILD_ACTIONS_FILE, "w");
    if (file == NULL)
    {
        return;
    }

    snprintf(
        rebuild_name,
        sizeof(rebuild_name),
        "rebuild_%s",
        (part_name != NULL && part_name[0] != '\0') ? part_name : "part");

    diameter = (report->overall_size[0] > report->overall_size[1]) ? report->overall_size[0] : report->overall_size[1];
    height = report->overall_size[2];
    if (height <= 0.0) height = 10.0;
    if (diameter <= 0.0) diameter = 10.0;

    if (report->cut_dims_count > 0)
    {
        slot_width = report->cut_dims[0];
        if (slot_width <= 0.0 && report->cut_dims_count > 1) slot_width = report->cut_dims[1];
        if (slot_width <= 0.0) slot_width = 0.5;
        slot_length = (report->cut_dims_count > 2 && report->cut_dims[2] > 0.0) ? report->cut_dims[2] : (diameter * 0.4);
    }

    if (report->round_dims_count > 0 && report->round_dims[0] > 0.0)
    {
        round_radius = report->round_dims[0];
        round2_radius = round_radius * 0.5;
    }

    fprintf(file, "# Auto-generated from current_model_rebuild_signature.txt\n");
    fprintf(file, "action=create_part;name=%s;\n", rebuild_name);

    if (report->protrusion_feature_count > 0 &&
        report->round_feature_count >= 2 &&
        report->overall_size[0] <= 4.0 &&
        report->overall_size[1] <= 4.0 &&
        report->overall_size[2] <= 10.0)
    {
        fprintf(file, "action=create_cylinder;diameter=%.3f;height=%.3f;\n", diameter, height);
    }
    else
    {
        fprintf(
            file,
            "action=create_block;length=%.3f;width=%.3f;height=%.3f;\n",
            report->overall_size[0] > 0.0 ? report->overall_size[0] : 10.0,
            report->overall_size[1] > 0.0 ? report->overall_size[1] : 10.0,
            report->overall_size[2] > 0.0 ? report->overall_size[2] : 10.0);
    }

    if (slot_width > 0.0 && slot_length > 0.0)
    {
        fprintf(file, "action=cut_slot;slot_width=%.3f;slot_length=%.3f;\n", slot_width, slot_length);
        slot2_width = slot_width * 0.65;
        slot2_length = slot_length * 0.65;
        if (slot2_width > 0.05 && slot2_length > 0.05)
        {
            fprintf(file, "action=cut_slot_secondary;slot_width=%.3f;slot_length=%.3f;\n", slot2_width, slot2_length);
        }
    }

    if (round_radius > 0.0)
    {
        fprintf(file, "action=round_edge;radius=%.3f;\n", round_radius);
        if (round2_radius > 0.02)
        {
            fprintf(file, "action=round_edge_secondary;radius=%.3f;\n", round2_radius);
        }
    }

    fprintf(file, "action=save_model;suggestedName=%s;\n", rebuild_name);
    fclose(file);
}

static void CodexWriteRebuildFeatureGraph(
    const char *part_name,
    const CodexSolidGeoReport *report)
{
    FILE *file;
    char rebuild_name[128];
    double diameter;
    double height;
    double slot_width = 0.0;
    double slot_length = 0.0;
    double slot2_width = 0.0;
    double slot2_length = 0.0;
    double round_radius = 0.0;
    double round2_radius = 0.0;
    int use_cylinder;

    if (report == NULL)
    {
        return;
    }

    file = fopen(CODEX_REBUILD_GRAPH_FILE, "w");
    if (file == NULL)
    {
        return;
    }

    snprintf(
        rebuild_name,
        sizeof(rebuild_name),
        "rebuild_%s",
        (part_name != NULL && part_name[0] != '\0') ? part_name : "part");

    diameter = (report->overall_size[0] > report->overall_size[1]) ? report->overall_size[0] : report->overall_size[1];
    height = report->overall_size[2];
    if (height <= 0.0) height = 10.0;
    if (diameter <= 0.0) diameter = 10.0;

    if (report->cut_dims_count > 0)
    {
        slot_width = report->cut_dims[0];
        if (slot_width <= 0.0 && report->cut_dims_count > 1) slot_width = report->cut_dims[1];
        if (slot_width <= 0.0) slot_width = 0.5;
        slot_length = (report->cut_dims_count > 2 && report->cut_dims[2] > 0.0) ? report->cut_dims[2] : (diameter * 0.4);
    }

    if (report->round_dims_count > 0 && report->round_dims[0] > 0.0)
    {
        round_radius = report->round_dims[0];
        round2_radius = round_radius * 0.5;
    }

    use_cylinder =
        (report->protrusion_feature_count > 0 &&
         report->round_feature_count >= 2 &&
         report->overall_size[0] <= 4.0 &&
         report->overall_size[1] <= 4.0 &&
         report->overall_size[2] <= 10.0) ? 1 : 0;

    fprintf(file, "mode=rebuild_feature_graph\n");
    fprintf(file, "part_name=%s\n", rebuild_name);
    fprintf(file, "shape_guess=%s\n", (use_cylinder ? "screw_like_part" : "generic_mechanical_part"));
    fprintf(file, "node.1.id=base\n");
    fprintf(file, "node.1.type=%s\n", use_cylinder ? "create_cylinder" : "create_block");
    fprintf(file, "node.1.depends_on=(root)\n");
    fprintf(file, "node.1.sketch_plane_ref=TOP\n");
    fprintf(file, "node.1.orient_ref=FRONT\n");
    if (use_cylinder)
    {
        fprintf(file, "node.1.params=diameter:%.3f;height:%.3f\n", diameter, height);
    }
    else
    {
        fprintf(
            file,
            "node.1.params=length:%.3f;width:%.3f;height:%.3f\n",
            report->overall_size[0] > 0.0 ? report->overall_size[0] : 10.0,
            report->overall_size[1] > 0.0 ? report->overall_size[1] : 10.0,
            report->overall_size[2] > 0.0 ? report->overall_size[2] : 10.0);
    }

    if (slot_width > 0.0 && slot_length > 0.0)
    {
        fprintf(file, "node.2.id=head_slot\n");
        fprintf(file, "node.2.type=cut_slot\n");
        fprintf(file, "node.2.depends_on=base\n");
        fprintf(file, "node.2.sketch_plane_ref=face:base:top\n");
        fprintf(file, "node.2.orient_ref=datum:RIGHT\n");
        fprintf(file, "node.2.placement_refs=center_of(base)\n");
        fprintf(file, "node.2.depth_rule=blind_or_through_auto\n");
        fprintf(file, "node.2.params=slot_width:%.3f;slot_length:%.3f\n", slot_width, slot_length);

        slot2_width = slot_width * 0.65;
        slot2_length = slot_length * 0.65;
        if (slot2_width > 0.05 && slot2_length > 0.05)
        {
            fprintf(file, "node.2b.id=head_slot_secondary\n");
            fprintf(file, "node.2b.type=cut_slot_secondary\n");
            fprintf(file, "node.2b.depends_on=head_slot\n");
            fprintf(file, "node.2b.sketch_plane_ref=face:base:top\n");
            fprintf(file, "node.2b.orient_ref=datum:RIGHT\n");
            fprintf(file, "node.2b.placement_refs=center_of(base)\n");
            fprintf(file, "node.2b.depth_rule=blind_or_through_auto\n");
            fprintf(file, "node.2b.params=slot_width:%.3f;slot_length:%.3f\n", slot2_width, slot2_length);
        }
    }

    if (round_radius > 0.0)
    {
        fprintf(file, "node.3.id=edge_round\n");
        fprintf(file, "node.3.type=round_edge\n");
        fprintf(file, "node.3.depends_on=%s\n", (slot2_width > 0.0 && slot2_length > 0.0) ? "head_slot_secondary" : ((slot_width > 0.0 && slot_length > 0.0) ? "head_slot" : "base"));
        fprintf(file, "node.3.selection_rule=primary_outer_edges\n");
        fprintf(file, "node.3.params=radius:%.3f\n", round_radius);

        if (round2_radius > 0.02)
        {
            fprintf(file, "node.3b.id=edge_round_secondary\n");
            fprintf(file, "node.3b.type=round_edge_secondary\n");
            fprintf(file, "node.3b.depends_on=edge_round\n");
            fprintf(file, "node.3b.selection_rule=primary_outer_edges\n");
            fprintf(file, "node.3b.params=radius:%.3f\n", round2_radius);
        }
    }

    fprintf(file, "node.99.id=save\n");
    fprintf(file, "node.99.type=save_model\n");
    fprintf(file, "node.99.depends_on=%s\n",
        (round2_radius > 0.02) ? "edge_round_secondary" :
        ((round_radius > 0.0) ? "edge_round" :
        ((slot2_width > 0.0 && slot2_length > 0.0) ? "head_slot_secondary" :
        ((slot_width > 0.0 && slot_length > 0.0) ? "head_slot" : "base"))));
    fprintf(file, "node.99.params=suggestedName:%s\n", rebuild_name);
    fclose(file);
}

static void CodexInferLearningProfile(
    const CodexSolidGeoReport *report,
    char *objective,
    size_t objective_size,
    char *recipe,
    size_t recipe_size,
    char *checks,
    size_t checks_size,
    char *next_iter,
    size_t next_iter_size,
    double *confidence)
{
    double local_confidence = 0.15;
    int step_index = 1;
    int has_base;
    int has_remove;
    int has_hole;
    int has_finish;
    int has_sketch_signal;
    int has_plane_signal;
    char line[192];

    if (objective != NULL && objective_size > 0)
    {
        objective[0] = '\0';
    }
    if (recipe != NULL && recipe_size > 0)
    {
        recipe[0] = '\0';
    }
    if (checks != NULL && checks_size > 0)
    {
        checks[0] = '\0';
    }
    if (next_iter != NULL && next_iter_size > 0)
    {
        next_iter[0] = '\0';
    }

    if (report == NULL)
    {
        if (confidence != NULL) *confidence = 0.0;
        return;
    }

    has_base = (report->protrusion_feature_count > 0) ? 1 : 0;
    has_remove = (report->cut_feature_count > 0) ? 1 : 0;
    has_hole = (report->hole_feature_count > 0) ? 1 : 0;
    has_finish = (report->round_feature_count > 0 || report->chamfer_feature_count > 0) ? 1 : 0;
    has_sketch_signal = (report->sketch_feature_count > 0) ? 1 : 0;
    has_plane_signal = (report->projection_surface_found || report->projection_global_pair_found || report->default_plane_pair_found) ? 1 : 0;

    if (objective != NULL && objective_size > 0)
    {
        if (has_base)
        {
            snprintf(objective, objective_size, "infer_human_workflow_from_base_to_detail");
        }
        else
        {
            snprintf(objective, objective_size, "infer_plane_sketch_and_feature_order");
        }
    }

    if (recipe != NULL && recipe_size > 0)
    {
        if (has_base)
        {
            snprintf(line, sizeof(line), "%d.base_shape_from_closed_sketch", step_index++);
            CodexAppendText(recipe, recipe_size, line);
        }
        if (has_remove)
        {
            if (recipe[0] != '\0') CodexAppendText(recipe, recipe_size, " | ");
            snprintf(line, sizeof(line), "%d.remove_material_with_cut", step_index++);
            CodexAppendText(recipe, recipe_size, line);
        }
        if (has_hole)
        {
            if (recipe[0] != '\0') CodexAppendText(recipe, recipe_size, " | ");
            snprintf(line, sizeof(line), "%d.add_functional_holes", step_index++);
            CodexAppendText(recipe, recipe_size, line);
        }
        if (has_finish)
        {
            if (recipe[0] != '\0') CodexAppendText(recipe, recipe_size, " | ");
            snprintf(line, sizeof(line), "%d.finish_edges_with_round_or_chamfer", step_index++);
            CodexAppendText(recipe, recipe_size, line);
        }
        if (recipe[0] == '\0')
        {
            snprintf(recipe, recipe_size, "1.collect_plane_and_sketch_signals | 2.build_first_feature | 3.expand_feature_chain");
        }
    }

    if (checks != NULL && checks_size > 0)
    {
        snprintf(
            checks,
            checks_size,
            "check_sketch=feature:%d,closed:%d,setup:%d,entities:%d; check_planes=default:%d,projection:%d; check_dims=observed:%d",
            report->sketch_feature_count,
            report->sketch_closed_loop_feature_count,
            report->sketch_setup_plane_feature_count,
            report->sketch_total_entity_count,
            report->default_plane_pair_found,
            report->projection_surface_found || report->projection_global_pair_found,
            report->dimension_observed_count);
    }

    if (next_iter != NULL && next_iter_size > 0)
    {
        if (has_sketch_signal && has_plane_signal)
        {
            snprintf(next_iter, next_iter_size, "next_add_dimension_and_constraint_inference");
        }
        else if (has_sketch_signal)
        {
            snprintf(next_iter, next_iter_size, "next_add_plane_reference_reasoning");
        }
        else
        {
            snprintf(next_iter, next_iter_size, "next_add_sketch_entity_and_closed_loop_capture");
        }
    }

    if (report->modeling_feature_count > 0) local_confidence += 0.20;
    if (has_sketch_signal) local_confidence += 0.20;
    if (report->sketch_closed_loop_feature_count > 0) local_confidence += 0.20;
    if (report->sketch_setup_plane_feature_count > 0) local_confidence += 0.10;
    if (has_plane_signal) local_confidence += 0.10;
    if (report->outline_found) local_confidence += 0.10;
    if (local_confidence > 0.98) local_confidence = 0.98;

    if (confidence != NULL)
    {
        *confidence = local_confidence;
    }
}

static void CodexWriteModelLearningReport(
    const char *part_name,
    const CodexSolidGeoReport *report)
{
    FILE *file;
    char objective[192];
    char recipe[640];
    char checks[320];
    char next_iter[256];
    double confidence = 0.0;
    char shape_guess[96];
    char appearance_summary[192];
    double shape_confidence = 0.45;

    if (report == NULL)
    {
        return;
    }

    CodexInferLearningProfile(
        report,
        objective,
        sizeof(objective),
        recipe,
        sizeof(recipe),
        checks,
        sizeof(checks),
        next_iter,
        sizeof(next_iter),
        &confidence);

    file = fopen(CODEX_MODEL_LEARNING_FILE, "w");
    if (file == NULL)
    {
        return;
    }

    snprintf(shape_guess, sizeof(shape_guess), "generic_mechanical_part");
    snprintf(appearance_summary, sizeof(appearance_summary), "multi_feature solid with base + cuts/rounds");
    if (report->protrusion_feature_count >= 1 &&
        report->round_feature_count >= 2 &&
        report->cut_feature_count >= 2 &&
        report->overall_size[0] <= 3.5 &&
        report->overall_size[1] <= 3.5 &&
        report->overall_size[2] <= 8.0)
    {
        snprintf(shape_guess, sizeof(shape_guess), "screw_like_part");
        snprintf(appearance_summary, sizeof(appearance_summary), "small rotational-like screw body with head/slot cuts and edge rounds");
        shape_confidence = 0.82;
    }

    fprintf(file, "mode=learning_profile\n");
    fprintf(file, "part=%s\n", part_name != NULL ? part_name : "(unknown)");
    fprintf(file, "shape_guess=%s\n", shape_guess);
    fprintf(file, "appearance_summary=%s\n", appearance_summary);
    fprintf(file, "shape_confidence=%.3f\n", shape_confidence);
    fprintf(
        file,
        "minimal_dimensions=lwh:%.3f,%.3f,%.3f;base:%s%.3f,%.3f,%.3f;cut:%s%.3f,%.3f,%.3f;hole:%s%.3f,%.3f;round:%s%.3f,%.3f\n",
        report->overall_size[0], report->overall_size[1], report->overall_size[2],
        report->base_dims_count > 0 ? "" : "n/a,",
        report->base_dims[0], report->base_dims[1], report->base_dims[2],
        report->cut_dims_count > 0 ? "" : "n/a,",
        report->cut_dims[0], report->cut_dims[1], report->cut_dims[2],
        report->hole_dims_count > 0 ? "" : "n/a,",
        report->hole_dims[0], report->hole_dims[1],
        report->round_dims_count > 0 ? "" : "n/a,",
        report->round_dims[0], report->round_dims[1]);
    fprintf(file, "recipe=%s\n", recipe);
    fprintf(file, "core_checks=sketch:%d/%d dims:%d\n",
        report->sketch_feature_count,
        report->sketch_closed_loop_feature_count,
        report->dimension_observed_count);
    fprintf(file, "learning_confidence=%.3f\n", confidence);
    fprintf(file, "next_iter=%s\n", next_iter);
    fclose(file);
}

static ProError CodexAnalyzeCurrentSolid(
    ProSolid solid,
    const char *part_name,
    CodexSolidGeoReport *report)
{
    ProError status = PRO_TK_NO_ERROR;
    Pro3dPnt outline[2];
    ProSelection place_plane = NULL;
    ProSelection orient_plane = NULL;
    ProSelection largest_surface = NULL;
    ProSelection largest_edge_1 = NULL;
    ProSelection largest_edge_2 = NULL;
    ProSelection proj_surface = NULL;
    ProSelection proj_edge_1 = NULL;
    ProSelection proj_edge_2 = NULL;
    ProSelection global_edge_1 = NULL;
    ProSelection global_edge_2 = NULL;
    ProSelection datum_1 = NULL;
    ProSelection datum_2 = NULL;
    CodexEdgeReferenceContext global_context;
    CodexFeatureMethodContext feature_method_context;
    char line[160];

    if (report == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    memset(report, 0, sizeof(*report));
    memset(&global_context, 0, sizeof(global_context));
    memset(&feature_method_context, 0, sizeof(feature_method_context));
    global_context.solid = solid;

    status = ProSolidOutlineGet(solid, outline);
    report->outline_found = (status == PRO_TK_NO_ERROR) ? 1 : 0;
    CodexDebugStepStatusLine("analyze_solid_outline", status, line, sizeof(line));
    if (status == PRO_TK_NO_ERROR)
    {
        int axis;
        for (axis = 0; axis < 3; ++axis)
        {
            report->outline_min[axis] = outline[0][axis];
            report->outline_max[axis] = outline[1][axis];
            report->overall_size[axis] = outline[1][axis] - outline[0][axis];
        }

        report->target_point[0] = report->outline_min[0] + 8.0;
        report->target_point[1] = report->outline_max[1] - 8.0;
        report->target_point[2] = report->outline_max[2];
        report->target_point_ready = 1;
        snprintf(report->target_point_role, sizeof(report->target_point_role), "top_left_inset_candidate");
        report->target_point_confidence = 0.35;
        snprintf(
            report->target_point_evidence,
            sizeof(report->target_point_evidence),
            "derived_from_solid_outline_with_fixed_inset");
    }
    else
    {
        status = PRO_TK_NO_ERROR;
    }

    status = CodexFindDefaultDatumPlaneSelections(solid, &place_plane, &orient_plane);
    report->default_plane_pair_found = (status == PRO_TK_NO_ERROR) ? 1 : 0;
    CodexDebugStepStatusLine("analyze_default_plane_pair", status, line, sizeof(line));

    status = CodexCountPlanarSurfaces(solid, &report->planar_surface_count);
    CodexDebugStepStatusLine("analyze_planar_surface_count", status, line, sizeof(line));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexFindLargestPlanarSurfaceAndEdges(solid, &largest_surface, &largest_edge_1, &largest_edge_2);
    report->largest_plane_found = (status == PRO_TK_NO_ERROR) ? 1 : 0;
    report->largest_plane_edge_pair_found = report->largest_plane_found;
    CodexDebugStepStatusLine("analyze_largest_plane", status, line, sizeof(line));
    if (status == PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("analyze_back_face_candidate=largest_planar_surface");
        snprintf(report->primary_placement_face_role, sizeof(report->primary_placement_face_role), "largest_planar_face");
        snprintf(
            report->primary_placement_face_evidence,
            sizeof(report->primary_placement_face_evidence),
            "largest planar surface with orthogonal edge pair");
    }

    if (largest_surface != NULL)
    {
        CodexEdgeReferenceContext largest_context;
        ProModelitem surface_item;
        ProSurface surface = NULL;
        memset(&largest_context, 0, sizeof(largest_context));
        largest_context.solid = solid;
        if (ProSelectionModelitemGet(largest_surface, &surface_item) == PRO_TK_NO_ERROR &&
            ProGeomitemToSurface((ProGeomitem *)&surface_item, &surface) == PRO_TK_NO_ERROR &&
            CodexCollectLineEdgeSelectionsOnSurface(solid, surface, &largest_context) == PRO_TK_NO_ERROR)
        {
            int i;
            int j;
            for (i = 0; i < largest_context.count; ++i)
            {
                for (j = i + 1; j < largest_context.count; ++j)
                {
                    double dot = fabs(
                        largest_context.directions[i][0] * largest_context.directions[j][0] +
                        largest_context.directions[i][1] * largest_context.directions[j][1] +
                        largest_context.directions[i][2] * largest_context.directions[j][2]);
                    if (dot < 0.15)
                    {
                        double score = largest_context.lengths[i] * largest_context.lengths[j];
                        if (score > report->largest_plane_score)
                        {
                            report->largest_plane_score = score;
                            report->largest_plane_edge_len_1 = largest_context.lengths[i];
                            report->largest_plane_edge_len_2 = largest_context.lengths[j];
                        }
                    }
                }
            }
        }
        CodexFreeEdgeReferenceContext(&largest_context);
    }

    if (report->largest_plane_found)
    {
        double outline_area = 0.0;
        double edge_area = report->largest_plane_edge_len_1 * report->largest_plane_edge_len_2;
        if (report->outline_found)
        {
            double size_a = report->overall_size[0];
            double size_b = report->overall_size[1];
            double size_c = report->overall_size[2];
            double areas[3];
            areas[0] = size_a * size_b;
            areas[1] = size_a * size_c;
            areas[2] = size_b * size_c;
            outline_area = areas[0];
            if (areas[1] > outline_area) outline_area = areas[1];
            if (areas[2] > outline_area) outline_area = areas[2];
        }
        report->primary_placement_face_score = edge_area;
        if (outline_area > 1e-9)
        {
            report->primary_placement_face_confidence = edge_area / outline_area;
            if (report->primary_placement_face_confidence > 0.98) report->primary_placement_face_confidence = 0.98;
        }
        else
        {
            report->primary_placement_face_confidence = 0.60;
        }
    }

    status = CodexFindProjectionSurfaceAndEdges(solid, &proj_surface, &proj_edge_1, &proj_edge_2);
    report->projection_surface_found = (status == PRO_TK_NO_ERROR) ? 1 : 0;
    CodexDebugStepStatusLine("analyze_projection_surface_pair", status, line, sizeof(line));
    if (report->projection_surface_found)
    {
        snprintf(report->orientation_reference_role, sizeof(report->orientation_reference_role), "surface_edge_pair");
        report->orientation_reference_confidence = 0.85;
        snprintf(report->orientation_reference_evidence, sizeof(report->orientation_reference_evidence), "projection surface with orthogonal edges");
    }

    status = CodexFindProjectionEdgesAcrossSolid(solid, &global_edge_1, &global_edge_2);
    report->projection_global_pair_found = (status == PRO_TK_NO_ERROR) ? 1 : 0;
    CodexDebugStepStatusLine("analyze_projection_global_pair", status, line, sizeof(line));
    if (!report->projection_surface_found && report->projection_global_pair_found)
    {
        snprintf(report->orientation_reference_role, sizeof(report->orientation_reference_role), "global_edge_pair");
        report->orientation_reference_confidence = 0.70;
        snprintf(report->orientation_reference_evidence, sizeof(report->orientation_reference_evidence), "orthogonal edges chosen from whole-solid planar edge pool");
    }

    {
        ProSolidBody *bodies = NULL;
        int body_count = 0;
        int body_index;
        status = ProSolidBodiesCollect(solid, &bodies);
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProArraySizeGet((ProArray)bodies, &body_count);
        }
        if (status == PRO_TK_NO_ERROR)
        {
            for (body_index = 0; body_index < body_count; ++body_index)
            {
                status = ProSolidBodySurfaceVisit(&bodies[body_index], CodexVisitPlaneSurfaceCollectEdges, &global_context);
                if (status == PRO_TK_E_NOT_FOUND)
                {
                    status = PRO_TK_NO_ERROR;
                }
                if (status != PRO_TK_NO_ERROR)
                {
                    break;
                }
            }
        }
        if (bodies != NULL)
        {
            ProArrayFree((ProArray *)&bodies);
        }
    }
    report->projection_global_edge_pool_count = global_context.count;
    snprintf(line, sizeof(line), "analyze_projection_global_edge_pool=%d", report->projection_global_edge_pool_count);
    CodexAppendDebugFile(line);

    status = ProSolidFeatVisit(solid, CodexVisitFeatureMethod, NULL, &feature_method_context);
    if (status == PRO_TK_NO_ERROR || status == PRO_TK_E_NOT_FOUND)
    {
        status = PRO_TK_NO_ERROR;
        report->modeling_feature_count = feature_method_context.modeling_feature_count;
        report->protrusion_feature_count = feature_method_context.protrusion_feature_count;
        report->hole_feature_count = feature_method_context.hole_feature_count;
        report->round_feature_count = feature_method_context.round_feature_count;
        report->chamfer_feature_count = feature_method_context.chamfer_feature_count;
        report->cut_feature_count = feature_method_context.cut_feature_count;
        report->curve_feature_count = feature_method_context.curve_feature_count;
        report->sketch_feature_count = feature_method_context.sketch_feature_count;
        report->sketch_closed_loop_feature_count = feature_method_context.sketch_closed_loop_feature_count;
        report->sketch_setup_plane_feature_count = feature_method_context.sketch_setup_plane_feature_count;
        report->sketch_total_entity_count = feature_method_context.sketch_total_entity_count;
        report->dimension_observed_count = feature_method_context.dimension_observed_count;
        report->base_dims_count = feature_method_context.base_dims_count;
        report->base_dims[0] = feature_method_context.base_dims[0];
        report->base_dims[1] = feature_method_context.base_dims[1];
        report->base_dims[2] = feature_method_context.base_dims[2];
        report->cut_dims_count = feature_method_context.cut_dims_count;
        report->cut_dims[0] = feature_method_context.cut_dims[0];
        report->cut_dims[1] = feature_method_context.cut_dims[1];
        report->cut_dims[2] = feature_method_context.cut_dims[2];
        report->hole_dims_count = feature_method_context.hole_dims_count;
        report->hole_dims[0] = feature_method_context.hole_dims[0];
        report->hole_dims[1] = feature_method_context.hole_dims[1];
        report->round_dims_count = feature_method_context.round_dims_count;
        report->round_dims[0] = feature_method_context.round_dims[0];
        report->round_dims[1] = feature_method_context.round_dims[1];
        snprintf(
            report->inferred_feature_chain,
            sizeof(report->inferred_feature_chain),
            "%s",
            feature_method_context.inferred_feature_chain[0] != '\0' ? feature_method_context.inferred_feature_chain : "(none)");
        snprintf(
            report->feature_parameter_chain,
            sizeof(report->feature_parameter_chain),
            "%s",
            feature_method_context.feature_parameter_chain[0] != '\0' ? feature_method_context.feature_parameter_chain : "(none)");

        if (report->protrusion_feature_count > 0 && report->hole_feature_count > 0)
        {
            snprintf(report->inferred_modeling_method, sizeof(report->inferred_modeling_method), "extrude_first_then_hole_driven");
        }
        else if (report->protrusion_feature_count > 0 && report->round_feature_count > 0)
        {
            snprintf(report->inferred_modeling_method, sizeof(report->inferred_modeling_method), "extrude_first_then_round_refinement");
        }
        else if (report->curve_feature_count > 0 && report->protrusion_feature_count > 0)
        {
            snprintf(report->inferred_modeling_method, sizeof(report->inferred_modeling_method), "sketch_curve_then_protrusion_chain");
        }
        else if (report->protrusion_feature_count > 0)
        {
            snprintf(report->inferred_modeling_method, sizeof(report->inferred_modeling_method), "protrusion_dominant");
        }
        else
        {
            snprintf(report->inferred_modeling_method, sizeof(report->inferred_modeling_method), "unknown_or_nonstandard");
        }

        snprintf(
            line,
            sizeof(line),
            "analyze_feature_method=features:%d; chain:%s",
            report->modeling_feature_count,
            report->inferred_feature_chain);
        CodexAppendDebugFile(line);
    }
    CodexDebugStepStatusLine("analyze_feature_method_visit", status, line, sizeof(line));

    status = CodexFindNamedSurfaceSelection(solid, L"TOP", &datum_1);
    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexFindNamedSurfaceSelection(solid, L"RIGHT", &datum_2);
    }
    report->datum_projection_pair_found = (status == PRO_TK_NO_ERROR) ? 1 : 0;
    CodexDebugStepStatusLine("analyze_datum_projection_pair", status, line, sizeof(line));
    if (report->orientation_reference_role[0] == '\0' && report->datum_projection_pair_found)
    {
        snprintf(report->orientation_reference_role, sizeof(report->orientation_reference_role), "datum_intersection_pair");
        report->orientation_reference_confidence = 0.45;
        snprintf(report->orientation_reference_evidence, sizeof(report->orientation_reference_evidence), "fallback named datum surfaces");
    }

    if (report->target_point_ready && report->primary_placement_face_confidence >= 0.75)
    {
        report->target_point_confidence = 0.75;
        snprintf(report->target_point_evidence, sizeof(report->target_point_evidence), "solid outline + strong largest planar face candidate");
    }

    CodexWriteModelAnalysisReport(part_name, report);
    CodexWriteModelLearningReport(part_name, report);
    CodexWriteModelRebuildSignature(part_name, report);
    CodexWriteDetailedModelDump(solid, part_name, report);
    CodexWriteRebuildActionsPreview(part_name, report);
    CodexWriteRebuildFeatureGraph(part_name, report);
    CodexAppendDebugFile("analyze_current_solid_report_written=1");
    status = PRO_TK_NO_ERROR;

cleanup:
    if (place_plane != NULL) ProSelectionFree(&place_plane);
    if (orient_plane != NULL) ProSelectionFree(&orient_plane);
    if (largest_surface != NULL) ProSelectionFree(&largest_surface);
    if (largest_edge_1 != NULL) ProSelectionFree(&largest_edge_1);
    if (largest_edge_2 != NULL) ProSelectionFree(&largest_edge_2);
    if (proj_surface != NULL) ProSelectionFree(&proj_surface);
    if (proj_edge_1 != NULL) ProSelectionFree(&proj_edge_1);
    if (proj_edge_2 != NULL) ProSelectionFree(&proj_edge_2);
    if (global_edge_1 != NULL) ProSelectionFree(&global_edge_1);
    if (global_edge_2 != NULL) ProSelectionFree(&global_edge_2);
    if (datum_1 != NULL) ProSelectionFree(&datum_1);
    if (datum_2 != NULL) ProSelectionFree(&datum_2);
    CodexFreeEdgeReferenceContext(&global_context);
    return status;
}

static ProError CodexCreateSketchExtrudeFeature(
    ProSolid solid,
    double primary_size,
    double secondary_size,
    double depth,
    int std_direction_value,
    int material_side_value,
    int sketch_only,
    int feature_type,
    CodexSectionBuilderFn section_builder,
    const wchar_t *place_plane_name,
    const wchar_t *orient_plane_name,
    const char *mode_label,
    const char *section_stage_label,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    {
    ProError status = PRO_TK_NO_ERROR;
    ProErrorlist errors;
    ProErrorlist ext_errors;
    ProSelection model_sel = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProSelection place_plane_tree_sel = NULL;
    ProSelection orient_plane_tree_sel = NULL;
    ProSelection circle_proj_refs[2] = {NULL, NULL};
    ProSurface place_plane_surface = NULL;
    ProSurface orient_plane_surface = NULL;
    ProReference sketch_plane_ref = NULL;
    ProReference orient_plane_ref = NULL;
    ProMdl current_model = NULL;
    ProModelitem model_item;
    ProFeature sketch_feature;
    ProFeatureCreateOptions *opts = NULL;
    ProFeatureCreateOptions *redefine_opts = NULL;
    ProElement root = NULL;
    ProElement e_feature_type = NULL;
    ProElement e_curve_type = NULL;
    ProElement e_std_section = NULL;
    ProElement e_std_sec_setup_plane = NULL;
    ProElement e_std_sec_plane = NULL;
    ProElement e_std_sec_plane_view_dir = NULL;
    ProElement e_std_sec_plane_orient_dir = NULL;
    ProElement e_std_sec_plane_orient_ref = NULL;
    ProElement created_elemtree = NULL;
    ProElement sketch_element = NULL;
    ProSection section = NULL;
    ProElempath sketch_path = NULL;
    ProElempathItem path_items_nested[2];
    ProAsmcomppath comp_path;
    char stage_log[1024] = "";
    char ext_debug[256] = "";
    int projected_ref_ids[2] = {-1, -1};

    (void)feature_type;

    memset(&errors, 0, sizeof(errors));
    memset(&ext_errors, 0, sizeof(ext_errors));
    memset(&sketch_feature, 0, sizeof(sketch_feature));
    memset(&comp_path, 0, sizeof(comp_path));
    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }

    CodexAppendDebugFile("mode=external_sketch_extrude_no_internal");
    if (mode_label != NULL)
    {
        char line[192];
        snprintf(line, sizeof(line), "feature_branch=%s; primary=%.3f; secondary=%.3f; depth=%.3f", mode_label, primary_size, secondary_size, depth);
        CodexAppendDebugFile(line);
    }
    if (sketch_only)
    {
        CodexAppendDebugFile("sketch_only_mode=1");
    }

    if (place_plane_name != NULL && place_plane_name[0] != L'\0')
    {
        status = CodexFindNamedDatumPlaneReferenceSelection(solid, place_plane_name, &place_plane_sel, stage_log, sizeof(stage_log));
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "find_named_place_plane", status);
        CodexCheckpointDebug(stage_log);
    }
    else
    {
        status = CodexFindDefaultDatumPlaneSelections(solid, &place_plane_sel, &orient_plane_sel);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "find_default_planes", status);
        CodexCheckpointDebug(stage_log);
        if (status != PRO_TK_NO_ERROR)
        {
            status = CodexFindModelPlaneSurfaceSelections(solid, &place_plane_sel, &orient_plane_sel);
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "fallback_find_model_planes", status);
            CodexCheckpointDebug(stage_log);
        }
    }
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    if (orient_plane_sel == NULL && orient_plane_name != NULL && orient_plane_name[0] != L'\0')
    {
        status = CodexFindNamedDatumPlaneReferenceSelection(solid, orient_plane_name, &orient_plane_sel, stage_log, sizeof(stage_log));
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "find_named_orient_plane", status);
        CodexCheckpointDebug(stage_log);
    }
    else if (orient_plane_sel == NULL)
    {
        status = CodexFindNamedSurfaceSelection(solid, L"TOP", &orient_plane_sel);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "fallback_find_named_top_orient", status);
        CodexCheckpointDebug(stage_log);
    }
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = CodexSelectionToSurface(place_plane_sel, solid, &place_plane_surface);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_sec_plane_surface", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = CodexSelectionToSurface(orient_plane_sel, solid, &orient_plane_surface);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_orient_plane_surface", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = CodexCopySurfaceSelectionOfficial(solid, place_plane_surface, &place_plane_tree_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "copy_sec_plane_sel_official", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = CodexCopySurfaceSelectionOfficial(solid, orient_plane_surface, &orient_plane_tree_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "copy_orient_plane_sel_official", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "alloc_root", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CURVE, &e_feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_feature_type_curve", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = CodexElementInt(PRO_E_CURVE_TYPE, PRO_CURVE_TYPE_SKETCHED, &e_curve_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_curve_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_curve_type_sketched", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = ProElementAlloc(PRO_E_STD_SECTION, &e_std_section);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "add_std_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &e_std_sec_setup_plane);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_section, NULL, e_std_sec_setup_plane);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "add_std_sec_setup_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = ProSelectionToReference(place_plane_tree_sel, &sketch_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_PLANE, &e_std_sec_plane);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(e_std_sec_plane, sketch_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, PRO_SEC_VIEW_DIR_SIDE_ONE, &e_std_sec_plane_view_dir);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_view_dir);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_view_dir", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, CodexPlaceholderOrientDirChoose(place_plane_sel, orient_plane_sel), &e_std_sec_plane_orient_dir);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_orient_dir);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_orient_dir", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = ProSelectionToReference(orient_plane_tree_sel, &orient_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_PLANE_ORIENT_REF, &e_std_sec_plane_orient_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(e_std_sec_plane_orient_ref, orient_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_orient_ref);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_orient_ref", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = ProMdlCurrentGet(&current_model);
    if (status == PRO_TK_NO_ERROR) status = ProMdlToModelitem(current_model, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &sketch_feature, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "create_incomplete_sketch_feature", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = ProFeatureElemtreeExtract(&sketch_feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree);
    if (status == PRO_TK_NO_ERROR) status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR)
    {
        path_items_nested[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[0].path_item.elem_id = PRO_E_STD_SECTION;
        path_items_nested[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[1].path_item.elem_id = PRO_E_SKETCHER;
        status = ProElempathDataSet(sketch_path, path_items_nested, 2);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_sketch_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    if (section_builder == CodexBuildCircleSection)
    {
        ProError circle_proj_status = PRO_TK_NO_ERROR;

        circle_proj_status = CodexFindNamedProjectionPlaneSelection(solid, orient_plane_name, &circle_proj_refs[0]);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "prepare_circle_proj_refs", circle_proj_status);
        CodexCheckpointDebug(stage_log);
        if (circle_proj_status == PRO_TK_NO_ERROR)
        {
            circle_proj_status = ProSectionEntityFromProjection(section, circle_proj_refs[0], &projected_ref_ids[0]);
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "project_circle_ref0", circle_proj_status);
            CodexCheckpointDebug(stage_log);
        }
        if (circle_proj_status == PRO_TK_NO_ERROR)
        {
            circle_proj_status = CodexProjectSecondaryReferencePlane(
                solid,
                section,
                place_plane_name,
                orient_plane_name,
                &projected_ref_ids[1]);
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "project_circle_ref1", circle_proj_status);
            CodexCheckpointDebug(stage_log);
        }
        if (circle_proj_status != PRO_TK_NO_ERROR)
        {
            CodexAppendText(stage_log, sizeof(stage_log), "; circle_projection_optional_skip");
            CodexCheckpointDebug(stage_log);
        }
        status = PRO_TK_NO_ERROR;
    }
    else if (section_builder == CodexBuildRectangleSection || section_builder == CodexBuildHexagonSection || section_builder == CodexBuildLSection || section_builder == CodexBuildProfileJsonSection)
    {
        ProSelection rect_proj_refs[2] = {NULL, NULL};
        const wchar_t *fallback_ref_name = CodexChooseProjectedFallbackPlane(place_plane_name, orient_plane_name);
        ProError proj_status = PRO_TK_NO_ERROR;

        proj_status = CodexFindNamedProjectionPlaneSelection(solid, orient_plane_name, &rect_proj_refs[0]);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "prepare_rectangle_proj_ref0", proj_status);
        CodexCheckpointDebug(stage_log);
        if (proj_status == PRO_TK_NO_ERROR)
        {
            proj_status = ProSectionEntityFromProjection(section, rect_proj_refs[0], &projected_ref_ids[0]);
            CodexAppendStageStatus(
                stage_log,
                sizeof(stage_log),
                (section_builder == CodexBuildHexagonSection || section_builder == CodexBuildLSection || section_builder == CodexBuildProfileJsonSection) ? "project_polygon_ref0" : "project_rectangle_ref0",
                proj_status);
            CodexCheckpointDebug(stage_log);
        }
        if (section_builder == CodexBuildProfileJsonSection)
        {
            ProError secondary_status = CodexProjectSecondaryReferencePlane(
                solid,
                section,
                place_plane_name,
                orient_plane_name,
                &projected_ref_ids[1]);
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "prepare_rectangle_proj_ref1", secondary_status);
            CodexCheckpointDebug(stage_log);
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "project_polygon_ref1", secondary_status);
            CodexCheckpointDebug(stage_log);
            if (secondary_status != PRO_TK_NO_ERROR)
            {
                CodexAppendText(stage_log, sizeof(stage_log), "; project_polygon_ref1_optional_skip");
                CodexCheckpointDebug(stage_log);
            }
        }
        else if (proj_status == PRO_TK_NO_ERROR)
        {
            proj_status = CodexFindNamedSurfaceSelection(solid, fallback_ref_name, &rect_proj_refs[1]);
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "prepare_rectangle_proj_ref1", proj_status);
            CodexCheckpointDebug(stage_log);
            if (proj_status == PRO_TK_NO_ERROR)
            {
                proj_status = ProSectionEntityFromProjection(section, rect_proj_refs[1], &projected_ref_ids[1]);
                CodexAppendStageStatus(
                    stage_log,
                    sizeof(stage_log),
                    (section_builder == CodexBuildHexagonSection || section_builder == CodexBuildLSection || section_builder == CodexBuildProfileJsonSection) ? "project_polygon_ref1" : "project_rectangle_ref1",
                    proj_status);
                CodexCheckpointDebug(stage_log);
            }
        }
        if (rect_proj_refs[0] != NULL) ProSelectionFree(&rect_proj_refs[0]);
        if (rect_proj_refs[1] != NULL) ProSelectionFree(&rect_proj_refs[1]);
        if (proj_status != PRO_TK_NO_ERROR) goto cleanup_new;
    }

    status = CodexPopulateSectionForBuilder(section, section_builder, primary_size, secondary_size);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), section_stage_label, status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = ProElementSpecialvalueSet(sketch_element, (ProAppData)section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_sketch_section_back", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
    if (status == PRO_TK_NO_ERROR)
    {
        redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
        status = ProFeatureWithoptionsRedefine(&comp_path, &sketch_feature, created_elemtree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "redefine_sketch_feature", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    if (!sketch_only)
    {
        status = CodexCreateExternalSketchProtrusion(
            solid,
            &sketch_feature,
            depth,
            std_direction_value,
            material_side_value,
            &ext_errors,
            ext_debug,
            sizeof(ext_debug));
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "create_external_sketch_protrusion", status);
        if (ext_debug[0] != '\0')
        {
            CodexAppendText(stage_log, sizeof(stage_log), ext_debug);
        }
        CodexCheckpointDebug(stage_log);
    }
    else
    {
        status = PRO_TK_NO_ERROR;
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "skip_external_sketch_protrusion", status);
        CodexCheckpointDebug(stage_log);
    }

cleanup_new:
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
    if (created_elemtree != NULL) ProFeatureElemtreeFree(&sketch_feature, created_elemtree);
    if (root != NULL) ProElementFree(&root);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    if (place_plane_tree_sel != NULL) ProSelectionFree(&place_plane_tree_sel);
    if (orient_plane_tree_sel != NULL) ProSelectionFree(&orient_plane_tree_sel);
    if (circle_proj_refs[0] != NULL) ProSelectionFree(&circle_proj_refs[0]);
    if (circle_proj_refs[1] != NULL) ProSelectionFree(&circle_proj_refs[1]);
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    return status;
    }
    ProError status;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProModelitem model_item;
    ProFeature feature;
    ProFeatureCreateOptions *opts = NULL;
    ProElement root = NULL;
    ProElement e_feature_type = NULL;
    ProElement e_feature_form = NULL;
    ProElement e_ext_surf_cut_solid_type = NULL;
    ProElement e_remove_material = NULL;
    ProElement e_std_ext_depth = NULL;
    ProElement e_ext_depth_from = NULL;
    ProElement e_ext_depth_from_type = NULL;
    ProElement e_ext_depth_from_value = NULL;
    ProElement e_ext_depth_to = NULL;
    ProElement e_ext_depth_to_type = NULL;
    ProElement e_ext_depth_to_value = NULL;
    ProElement e_std_section = NULL;
    ProElement e_std_sec_setup_plane = NULL;
    ProElement e_std_sec_plane = NULL;
    ProElement e_std_sec_plane_view_dir = NULL;
    ProElement e_std_sec_plane_orient_dir = NULL;
    ProElement e_std_sec_plane_orient_ref = NULL;
    ProElement created_elemtree = NULL;
    ProElement sketch_element = NULL;
    ProElempath sketch_path = NULL;
    ProElempathItem path_items_direct[1];
    ProElempathItem path_items_nested[2];
    ProSection section = NULL;
    ProSection precheck_section = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProAsmcomppath comp_path;
    ProFeatureCreateOptions *redefine_opts = NULL;
    char stage_log[1024] = "";
    char mode_line[160];
    char precheck_fragment[160];
    double depth_value = 120.0;
    ProSectionShape precheck_shape = PRO_SECSHAPE_EMPTY;
    ProIntlist precheck_entity_ids = NULL;
    int precheck_entity_count = 0;
    int is_bracket_rib_mode = 0;
    int rib_safety_short_circuit = 0;

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&comp_path, 0, sizeof(comp_path));
    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }

    if (depth > 0.0)
    {
        depth_value = depth;
    }

    snprintf(mode_line, sizeof(mode_line), "mode=official_sample_ugsktfirstfeaturecreate_%s", mode_label);
    CodexAppendDebugFile(mode_line);
    snprintf(mode_line, sizeof(mode_line), "feature_branch=%s; primary=%.3f; secondary=%.3f; depth=%.3f", mode_label, primary_size, secondary_size, depth_value);
    CodexAppendDebugFile(mode_line);
    is_bracket_rib_mode = (feature_type != PRO_FEAT_FIRST_FEAT && strcmp(mode_label, "bracket_rib") == 0);

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "alloc_root", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TYPE, &e_feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_feature_type, feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_feature_type", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_FORM, &e_feature_form);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_feature_form, PRO_EXTRUDE);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_form);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_feature_form", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_EXT_DEPTH, &e_std_ext_depth);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_ext_depth);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "add_std_ext_depth", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    if (feature_type != PRO_FEAT_FIRST_FEAT)
    {
        status = ProElementAlloc(PRO_E_STD_SECTION, &e_std_section);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_section);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "add_std_section", status);
        CodexCheckpointDebug(stage_log);
        if (status != PRO_TK_NO_ERROR) goto cleanup;

        status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &e_std_sec_setup_plane);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_section, NULL, e_std_sec_setup_plane);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "add_std_sec_setup_plane", status);
        CodexCheckpointDebug(stage_log);
        if (status != PRO_TK_NO_ERROR) goto cleanup;

        if (is_bracket_rib_mode)
        {
            status = CodexFindModelPlaneSurfaceSelections(solid, &place_plane_sel, &orient_plane_sel);
        }
        else
        {
            status = CodexFindDefaultDatumPlaneSelections(solid, &place_plane_sel, &orient_plane_sel);
        }
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "find_default_planes", status);
        CodexCheckpointDebug(stage_log);
        if (status != PRO_TK_NO_ERROR)
        {
            if (is_bracket_rib_mode)
            {
                rib_safety_short_circuit = 1;
                CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_create_skipped_for_safety", status);
                CodexCheckpointDebug(stage_log);
            }
            goto cleanup;
        }

        status = CodexElementSelection(PRO_E_STD_SEC_PLANE, place_plane_sel, &e_std_sec_plane);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_plane", status);
        CodexCheckpointDebug(stage_log);
        if (status != PRO_TK_NO_ERROR) goto cleanup;

        status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, PRO_SEC_VIEW_DIR_SIDE_ONE, &e_std_sec_plane_view_dir);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_view_dir);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_view_dir", status);
        CodexCheckpointDebug(stage_log);
        if (status != PRO_TK_NO_ERROR) goto cleanup;

        status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, PRO_SEC_ORIENT_DIR_UP, &e_std_sec_plane_orient_dir);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_orient_dir);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_orient_dir", status);
        CodexCheckpointDebug(stage_log);
        if (status != PRO_TK_NO_ERROR) goto cleanup;

        status = CodexElementSelection(PRO_E_STD_SEC_PLANE_ORIENT_REF, orient_plane_sel, &e_std_sec_plane_orient_ref);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_orient_ref);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_orient_ref", status);
        CodexCheckpointDebug(stage_log);
        if (status != PRO_TK_NO_ERROR) goto cleanup;
    }

    if (is_bracket_rib_mode)
    {
        status = (place_plane_sel != NULL && orient_plane_sel != NULL) ? PRO_TK_NO_ERROR : PRO_TK_GENERAL_ERROR;
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "precheck_rib_inputs", status);
        CodexCheckpointDebug(stage_log);
        if (status != PRO_TK_NO_ERROR)
        {
            rib_safety_short_circuit = 1;
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_create_skipped_for_safety", status);
            CodexCheckpointDebug(stage_log);
            goto cleanup;
        }

        status = section_builder(&precheck_section, primary_size, secondary_size);
        if (status == PRO_TK_NO_ERROR) status = ProSectionShapeGet(precheck_section, &precheck_shape);
        if (status == PRO_TK_NO_ERROR) status = ProSectionEntityIdsGet(precheck_section, &precheck_entity_ids, &precheck_entity_count);
        if (status == PRO_TK_NO_ERROR && precheck_shape == PRO_SECSHAPE_EMPTY) status = PRO_TK_GENERAL_ERROR;
        if (status == PRO_TK_NO_ERROR && precheck_entity_count <= 0) status = PRO_TK_GENERAL_ERROR;
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "precheck_rib_section", status);
        if (status == PRO_TK_NO_ERROR)
        {
            snprintf(
                precheck_fragment,
                sizeof(precheck_fragment),
                "; rib_precheck_shape=%d; rib_precheck_entities=%d",
                (int)precheck_shape,
                precheck_entity_count);
            CodexAppendText(stage_log, sizeof(stage_log), precheck_fragment);
        }
        CodexCheckpointDebug(stage_log);
        if (status != PRO_TK_NO_ERROR)
        {
            rib_safety_short_circuit = 1;
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_create_skipped_for_safety", status);
            CodexCheckpointDebug(stage_log);
            goto cleanup;
        }
    }

    status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM, &e_ext_depth_from);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_ext_depth, NULL, e_ext_depth_from);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM_TYPE, &e_ext_depth_from_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_ext_depth_from_type, PRO_EXT_DEPTH_FROM_BLIND);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_from, NULL, e_ext_depth_from_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM_VALUE, &e_ext_depth_from_value);
    if (status == PRO_TK_NO_ERROR) status = ProElementDoubleSet(e_ext_depth_from_value, depth_value);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_from, NULL, e_ext_depth_from_value);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_depth_from", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_EXT_DEPTH_TO, &e_ext_depth_to);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_ext_depth, NULL, e_ext_depth_to);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_TO_TYPE, &e_ext_depth_to_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_ext_depth_to_type, PRO_EXT_DEPTH_TO_BLIND);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_to, NULL, e_ext_depth_to_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_TO_VALUE, &e_ext_depth_to_value);
    if (status == PRO_TK_NO_ERROR) status = ProElementDoubleSet(e_ext_depth_to_value, 0.0);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_to, NULL, e_ext_depth_to_value);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_depth_to", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "create_model_sel", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    if (is_bracket_rib_mode)
    {
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_create_attempt", PRO_TK_NO_ERROR);
        CodexCheckpointDebug(stage_log);
    }

    status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "create_incomplete_feature", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    ProArrayFree((ProArray *)&opts);
    opts = NULL;

    status = ProFeatureElemtreeExtract(&feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "extract_feature_tree", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    path_items_direct[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
    path_items_direct[0].path_item.elem_id = PRO_E_SKETCHER;
    path_items_nested[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
    path_items_nested[0].path_item.elem_id = PRO_E_STD_SECTION;
    path_items_nested[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
    path_items_nested[1].path_item.elem_id = PRO_E_SKETCHER;

    status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR) status = ProElempathDataSet(sketch_path, path_items_direct, 1);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
    if (status != PRO_TK_NO_ERROR)
    {
        ProError nested_status = ProElempathDataSet(sketch_path, path_items_nested, 2);
        if (nested_status == PRO_TK_NO_ERROR)
        {
            nested_status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
        }
        status = nested_status;
    }
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_sketch_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = section_builder(&section, primary_size, secondary_size);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueSet(sketch_element, (ProAppData)section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), section_stage_label, status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
        status = ProFeatureWithoptionsRedefine(&comp_path, &feature, created_elemtree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "redefine_feature", status);
    CodexCheckpointDebug(stage_log);

cleanup:
    if (is_bracket_rib_mode && rib_safety_short_circuit)
    {
        CodexAppendDebugFile("stage=rib_safety_return_begin");
        CodexAppendDebugFile("stage=rib_safety_return_end");
    }
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", stage_log[0] != '\0' ? stage_log : "; no debug generated");
    }
    CodexAppendDebugFile("stage=cleanup_official_sample_path");

    if (redefine_opts != NULL) ProArrayFree((ProArray *)&redefine_opts);
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (precheck_entity_ids != NULL) ProArrayFree((ProArray *)&precheck_entity_ids);
    if (precheck_section != NULL) ProSectionFree(&precheck_section);
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    if (sketch_path != NULL) ProElempathFree(&sketch_path);
    if (created_elemtree != NULL) ProFeatureElemtreeFree(&feature, created_elemtree);
    if (root != NULL) ProElementFree(&root);
    if (model_sel != NULL) ProSelectionFree(&model_sel);

    return status;
}

static ProError CodexCreateRectangleSketchCurve(
    ProSolid solid,
    double length,
    double width,
    double height,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    return CodexCreateSketchExtrudeFeature(
        solid,
        length,
        width,
        height,
        1,
        0,
        0,
        PRO_FEAT_FIRST_FEAT,
        CodexBuildRectangleSection,
        NULL,
        NULL,
        "rectangle",
        "build_rectangle_section",
        out_errors,
        debug_log,
        debug_log_size);
}

static ProError CodexCreateRectangleSketchCurveOnNamedPlanes(
    ProSolid solid,
    double length,
    double width,
    double height,
    const wchar_t *place_plane_name,
    const wchar_t *orient_plane_name,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    return CodexCreateSketchExtrudeFeature(
        solid,
        length,
        width,
        height,
        1,
        0,
        0,
        PRO_FEAT_FIRST_FEAT,
        CodexBuildRectangleSection,
        place_plane_name,
        orient_plane_name,
        "rectangle_on_named_planes",
        "build_rectangle_section",
        out_errors,
        debug_log,
        debug_log_size);
}

static const wchar_t *CodexChooseProjectedFallbackPlane(
    const wchar_t *place_plane_name,
    const wchar_t *orient_plane_name)
{
    static const wchar_t *candidates[] = {L"TOP", L"RIGHT", L"FRONT"};
    int i;

    for (i = 0; i < (int)(sizeof(candidates) / sizeof(candidates[0])); ++i)
    {
        const wchar_t *candidate = candidates[i];
        if (place_plane_name != NULL && _wcsicmp(candidate, place_plane_name) == 0)
        {
            continue;
        }
        if (orient_plane_name != NULL && _wcsicmp(candidate, orient_plane_name) == 0)
        {
            continue;
        }
        return candidate;
    }

    return L"FRONT";
}

static ProError CodexProjectSecondaryReferencePlane(
    ProSolid solid,
    ProSection section,
    const wchar_t *place_plane_name,
    const wchar_t *orient_plane_name,
    int *projected_ref_id)
{
    static const wchar_t *candidates[] = {L"TOP", L"RIGHT", L"FRONT"};
    int i;

    if (solid == NULL || section == NULL || projected_ref_id == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    for (i = 0; i < (int)(sizeof(candidates) / sizeof(candidates[0])); ++i)
    {
        const wchar_t *candidate = candidates[i];
        ProSelection candidate_sel = NULL;
        ProError status;
        char unused_log[64] = "";

        if (place_plane_name != NULL && _wcsicmp(candidate, place_plane_name) == 0)
        {
            continue;
        }
        if (orient_plane_name != NULL && _wcsicmp(candidate, orient_plane_name) == 0)
        {
            continue;
        }

        status = CodexFindNamedProjectionPlaneSelection(solid, candidate, &candidate_sel);
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProSectionEntityFromProjection(section, candidate_sel, projected_ref_id);
            ProSelectionFree(&candidate_sel);
            candidate_sel = NULL;
            if (status == PRO_TK_NO_ERROR)
            {
                return status;
            }
        }

        status = CodexFindNamedDatumPlaneReferenceSelection(
            solid,
            candidate,
            &candidate_sel,
            unused_log,
            sizeof(unused_log));
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProSectionEntityFromProjection(section, candidate_sel, projected_ref_id);
            ProSelectionFree(&candidate_sel);
            candidate_sel = NULL;
            if (status == PRO_TK_NO_ERROR)
            {
                return status;
            }
        }

        status = CodexFindNamedSurfaceSelection(solid, candidate, &candidate_sel);
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProSectionEntityFromProjection(section, candidate_sel, projected_ref_id);
            ProSelectionFree(&candidate_sel);
            candidate_sel = NULL;
            if (status == PRO_TK_NO_ERROR)
            {
                return status;
            }
        }
    }

    return PRO_TK_BAD_INPUTS;
}

static ProError CodexCreateRectangleSketchOnlyOnNamedPlanes(
    ProSolid solid,
    double length,
    double width,
    const wchar_t *place_plane_name,
    const wchar_t *orient_plane_name,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    return CodexCreateSketchExtrudeFeature(
        solid,
        length,
        width,
        0.0,
        1,
        0,
        1,
        PRO_FEAT_FIRST_FEAT,
        CodexBuildRectangleSection,
        place_plane_name,
        orient_plane_name,
        "rectangle_sketch_only_on_named_planes",
        "build_rectangle_section",
        out_errors,
        debug_log,
        debug_log_size);
}

static ProError CodexCreateRectangleSketchOnlyFeatureOnNamedPlanes(
    ProSolid solid,
    double length,
    double width,
    const wchar_t *place_plane_name,
    const wchar_t *projection_place_plane_name,
    const wchar_t *orient_plane_name,
    int use_projection_refs,
    ProFeature *out_sketch_feature,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status = PRO_TK_NO_ERROR;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProSelection place_plane_tree_sel = NULL;
    ProSelection orient_plane_tree_sel = NULL;
    ProSurface place_plane_surface = NULL;
    ProSurface orient_plane_surface = NULL;
    ProReference sketch_plane_ref = NULL;
    ProReference orient_plane_ref = NULL;
    ProMdl current_model = NULL;
    ProModelitem model_item;
    ProFeature sketch_feature;
    ProFeatureCreateOptions *opts = NULL;
    ProFeatureCreateOptions *redefine_opts = NULL;
    ProElement root = NULL;
    ProElement e_feature_type = NULL;
    ProElement e_curve_type = NULL;
    ProElement e_std_section = NULL;
    ProElement e_std_sec_setup_plane = NULL;
    ProElement e_std_sec_plane = NULL;
    ProElement e_std_sec_plane_view_dir = NULL;
    ProElement e_std_sec_plane_orient_dir = NULL;
    ProElement e_std_sec_plane_orient_ref = NULL;
    ProElement created_elemtree = NULL;
    ProElement sketch_element = NULL;
    ProSection section = NULL;
    ProElempath sketch_path = NULL;
    ProElempathItem path_items_nested[2];
    ProAsmcomppath comp_path;
    char stage_log[1024] = "";
    int projected_ref_ids[2] = {-1, -1};
    ProSelection rect_proj_refs[2] = {NULL, NULL};

    memset(&errors, 0, sizeof(errors));
    memset(&sketch_feature, 0, sizeof(sketch_feature));
    memset(&comp_path, 0, sizeof(comp_path));
    if (out_errors != NULL) memset(out_errors, 0, sizeof(*out_errors));
    if (out_sketch_feature != NULL) memset(out_sketch_feature, 0, sizeof(*out_sketch_feature));

    CodexAppendDebugFile(use_projection_refs ? "mode=external_sketch_fixed_module_with_projection" : "mode=external_sketch_fixed_module_direct_geometry");
    CodexAppendDebugFile(use_projection_refs ? "feature_branch=rectangle_sketch_only_on_named_planes_with_projection" : "feature_branch=rectangle_sketch_only_on_named_planes_direct_geometry");

    status = CodexFindNamedDatumPlaneReferenceSelection(solid, place_plane_name, &place_plane_sel, stage_log, sizeof(stage_log));
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "find_named_place_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFindNamedDatumPlaneReferenceSelection(solid, orient_plane_name, &orient_plane_sel, stage_log, sizeof(stage_log));
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "find_named_orient_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexSelectionToSurface(place_plane_sel, solid, &place_plane_surface);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_sec_plane_surface", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexSelectionToSurface(orient_plane_sel, solid, &orient_plane_surface);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_orient_plane_surface", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexCopySurfaceSelectionOfficial(solid, place_plane_surface, &place_plane_tree_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "copy_sec_plane_sel_official", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexCopySurfaceSelectionOfficial(solid, orient_plane_surface, &orient_plane_tree_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "copy_orient_plane_sel_official", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "alloc_root", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CURVE, &e_feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_feature_type_curve", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_CURVE_TYPE, PRO_CURVE_TYPE_SKETCHED, &e_curve_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_curve_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_curve_type_sketched", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_SECTION, &e_std_section);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "add_std_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &e_std_sec_setup_plane);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_section, NULL, e_std_sec_setup_plane);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "add_std_sec_setup_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(place_plane_tree_sel, &sketch_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_PLANE, &e_std_sec_plane);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(e_std_sec_plane, sketch_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, PRO_SEC_VIEW_DIR_SIDE_ONE, &e_std_sec_plane_view_dir);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_view_dir);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_view_dir", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, CodexPlaceholderOrientDirChoose(place_plane_sel, orient_plane_sel), &e_std_sec_plane_orient_dir);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_orient_dir);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_orient_dir", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(orient_plane_tree_sel, &orient_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_PLANE_ORIENT_REF, &e_std_sec_plane_orient_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(e_std_sec_plane_orient_ref, orient_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_orient_ref);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_orient_ref", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlCurrentGet(&current_model);
    if (status == PRO_TK_NO_ERROR) status = ProMdlToModelitem(current_model, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &sketch_feature, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "create_incomplete_sketch_feature", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureElemtreeExtract(&sketch_feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree);
    if (status == PRO_TK_NO_ERROR) status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR)
    {
        path_items_nested[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[0].path_item.elem_id = PRO_E_STD_SECTION;
        path_items_nested[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[1].path_item.elem_id = PRO_E_SKETCHER;
        status = ProElempathDataSet(sketch_path, path_items_nested, 2);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_sketch_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    if (use_projection_refs)
    {
        status = CodexFindNamedProjectionPlaneSelection(solid, orient_plane_name, &rect_proj_refs[0]);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "prepare_rectangle_proj_ref0", status);
        CodexCheckpointDebug(stage_log);
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProSectionEntityFromProjection(section, rect_proj_refs[0], &projected_ref_ids[0]);
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "project_rectangle_ref0", status);
            CodexCheckpointDebug(stage_log);
        }
        if (status == PRO_TK_NO_ERROR)
        {
            status = CodexProjectSecondaryReferencePlane(
                solid,
                section,
                projection_place_plane_name != NULL ? projection_place_plane_name : place_plane_name,
                orient_plane_name,
                &projected_ref_ids[1]);
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "prepare_rectangle_proj_ref1", status);
            CodexCheckpointDebug(stage_log);
        }
        if (status == PRO_TK_NO_ERROR)
        {
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "project_rectangle_ref1", status);
            CodexCheckpointDebug(stage_log);
        }
        if (status != PRO_TK_NO_ERROR) goto cleanup;
    }
    else
    {
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "skip_projection_refs_direct_geometry", PRO_TK_NO_ERROR);
        CodexCheckpointDebug(stage_log);
    }

    status = CodexPopulateSectionForBuilder(section, CodexBuildRectangleSection, length, width);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "build_rectangle_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementSpecialvalueSet(sketch_element, (ProAppData)section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_sketch_section_back", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
    if (status == PRO_TK_NO_ERROR)
    {
        redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
        status = ProFeatureWithoptionsRedefine(&comp_path, &sketch_feature, created_elemtree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "redefine_sketch_feature", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    if (out_sketch_feature != NULL)
    {
        *out_sketch_feature = sketch_feature;
    }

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
    if (created_elemtree != NULL) ProFeatureElemtreeFree(&sketch_feature, created_elemtree);
    if (root != NULL) ProElementFree(&root);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    if (place_plane_tree_sel != NULL) ProSelectionFree(&place_plane_tree_sel);
    if (orient_plane_tree_sel != NULL) ProSelectionFree(&orient_plane_tree_sel);
    if (rect_proj_refs[0] != NULL) ProSelectionFree(&rect_proj_refs[0]);
    if (rect_proj_refs[1] != NULL) ProSelectionFree(&rect_proj_refs[1]);
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    return status;
}

static ProError CodexCreateRectangleSketchCutOnNamedPlanes(
    ProSolid solid,
    double length,
    double width,
    double height,
    const wchar_t *place_plane_name,
    const wchar_t *projection_place_plane_name,
    const wchar_t *orient_plane_name,
    int std_direction_value,
    int material_side_value,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProErrorlist sketch_errors;
    ProFeature sketch_feature;
    char sketch_log[768] = "";
    char cut_log[768] = "";

    memset(&sketch_errors, 0, sizeof(sketch_errors));
    memset(&sketch_feature, 0, sizeof(sketch_feature));
    if (out_errors != NULL) memset(out_errors, 0, sizeof(*out_errors));

    status = CodexCreateRectangleSketchOnlyFeatureOnNamedPlanes(
        solid,
        length,
        width,
        place_plane_name,
        projection_place_plane_name,
        orient_plane_name,
        1,
        &sketch_feature,
        &sketch_errors,
        sketch_log,
        sizeof(sketch_log));
    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexCreateExternalSketchCut(
            solid,
            &sketch_feature,
            height,
            std_direction_value,
            material_side_value,
            out_errors,
            cut_log,
            sizeof(cut_log));
    }
    else if (out_errors != NULL && sketch_errors.error_number > 0)
    {
        out_errors->error_number = sketch_errors.error_number;
        out_errors->error_list = NULL;
    }

    if (debug_log != NULL && debug_log_size > 0)
    {
        if (status == PRO_TK_NO_ERROR)
        {
            if (sketch_log[0] != '\0' && cut_log[0] != '\0')
            {
                snprintf(debug_log, debug_log_size, "%s; sketch_pipeline=%s", cut_log, sketch_log);
            }
            else
            {
                snprintf(debug_log, debug_log_size, "%s", cut_log[0] != '\0' ? cut_log : sketch_log);
            }
        }
        else
        {
            if (sketch_log[0] != '\0' && cut_log[0] != '\0')
            {
                snprintf(debug_log, debug_log_size, "%s; cut_pipeline=%s", sketch_log, cut_log);
            }
            else
            {
                snprintf(debug_log, debug_log_size, "%s", sketch_log[0] != '\0' ? sketch_log : cut_log);
            }
        }
    }
    return status;
}

static ProError CodexCreateRectangleSketchProtrusionOnNamedPlanes(
    ProSolid solid,
    double length,
    double width,
    double height,
    const wchar_t *place_plane_name,
    const wchar_t *projection_place_plane_name,
    const wchar_t *orient_plane_name,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProErrorlist sketch_errors;
    ProFeature sketch_feature;
    char sketch_log[768] = "";
    char protrusion_log[768] = "";

    memset(&sketch_errors, 0, sizeof(sketch_errors));
    memset(&sketch_feature, 0, sizeof(sketch_feature));
    if (out_errors != NULL) memset(out_errors, 0, sizeof(*out_errors));

    status = CodexCreateRectangleSketchOnlyFeatureOnNamedPlanes(
        solid,
        length,
        width,
        place_plane_name,
        projection_place_plane_name,
        orient_plane_name,
        1,
        &sketch_feature,
        &sketch_errors,
        sketch_log,
        sizeof(sketch_log));
    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexCreateExternalSketchProtrusion(
            solid,
            &sketch_feature,
            height,
            1,
            0,
            out_errors,
            protrusion_log,
            sizeof(protrusion_log));
    }
    else if (out_errors != NULL && sketch_errors.error_number > 0)
    {
        out_errors->error_number = sketch_errors.error_number;
        out_errors->error_list = NULL;
    }

    if (debug_log != NULL && debug_log_size > 0)
    {
        if (status == PRO_TK_NO_ERROR)
        {
            if (sketch_log[0] != '\0' && protrusion_log[0] != '\0')
            {
                snprintf(debug_log, debug_log_size, "%s; sketch_pipeline=%s", protrusion_log, sketch_log);
            }
            else
            {
                snprintf(debug_log, debug_log_size, "%s", protrusion_log[0] != '\0' ? protrusion_log : sketch_log);
            }
        }
        else
        {
            if (sketch_log[0] != '\0' && protrusion_log[0] != '\0')
            {
                snprintf(debug_log, debug_log_size, "%s; protrusion_pipeline=%s", sketch_log, protrusion_log);
            }
            else
            {
                snprintf(debug_log, debug_log_size, "%s", sketch_log[0] != '\0' ? sketch_log : protrusion_log);
            }
        }
    }
    return status;
}

static ProError CodexCreateLowestYChamferEdge(
    ProSolid solid,
    double chamfer_size,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection edge_refs[4] = {NULL};
    int edge_count = 0;
    ProCollection collection = NULL;
    ProCrvcollinstr instr = NULL;
    ProReference reference = NULL;
    ProModelitem model_item;
    ProFeature created_feature;
    ProFeatureCreateOptions *opts = NULL;
    ProElement feat_tree = NULL;
    ProElement elem_feature_type = NULL;
    ProElement elem_feature_name = NULL;
    ProElement elem_sets = NULL;
    ProElement elem_set = NULL;
    ProElement elem_dim_schema = NULL;
    ProElement elem_chamfer_shape = NULL;
    ProElement elem_references = NULL;
    ProElement elem_reference_type = NULL;
    ProElement elem_curve_collection = NULL;
    ProElement elem_radii = NULL;
    ProElement elem_radius = NULL;
    ProElement elem_leg1 = NULL;
    ProElement elem_leg2 = NULL;
    ProElement elem_leg_type = NULL;
    ProElement elem_leg_value = NULL;
    ProElement elem_attach_type = NULL;
    ProElement elem_transitions = NULL;
    ProName wide_name;
    char last_step[192] = "";
    int i;
    double safe_size = chamfer_size > 0.0 ? chamfer_size : 0.2;

    memset(&errors, 0, sizeof(errors));
    memset(&created_feature, 0, sizeof(created_feature));
    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }

    CodexAppendDebugFile("mode=lowest_y_chamfer_edge");
    status = CodexCollectLowestYEdgeSelection(solid, edge_refs, 4, &edge_count);
    CodexDebugStepStatusLine("chamfer_collect_lowest_y_edge", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &feat_tree);
    CodexDebugStepStatusLine("chamfer_alloc_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CHAMFER, &elem_feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(feat_tree, NULL, elem_feature_type);
    CodexDebugStepStatusLine("chamfer_set_feature_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_FEATURE_NAME, &elem_feature_name);
    if (status == PRO_TK_NO_ERROR)
    {
        ProStringToWstring(wide_name, "CODEX_CHAMFER");
        status = ProElementWstringSet(elem_feature_name, wide_name);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(feat_tree, NULL, elem_feature_name);
    CodexDebugStepStatusLine("chamfer_set_feature_name", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_RNDCH_SETS, &elem_sets);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(feat_tree, NULL, elem_sets);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_RNDCH_SET, &elem_set);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_sets, NULL, elem_set);
    CodexDebugStepStatusLine("chamfer_add_set", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_RNDCH_DIMENSIONAL_SCHEMA, PRO_CHM_D_X_D, &elem_dim_schema);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_set, NULL, elem_dim_schema);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_RNDCH_CHAMFER_SHAPE, PRO_CHM_OFFSET_SURFACE, &elem_chamfer_shape);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_set, NULL, elem_chamfer_shape);
    CodexDebugStepStatusLine("chamfer_set_schema_shape", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_RNDCH_REFERENCES, &elem_references);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_set, NULL, elem_references);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_RNDCH_REFERENCE_TYPE, PRO_ROUND_REF_EDGE, &elem_reference_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_references, NULL, elem_reference_type);
    CodexDebugStepStatusLine("chamfer_add_references", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    if (edge_count > 0)
    {
        status = ProElementAlloc(PRO_E_STD_CURVE_COLLECTION_APPL, &elem_curve_collection);
        if (status == PRO_TK_NO_ERROR) status = ProCrvcollectionAlloc(&collection);
        if (status == PRO_TK_NO_ERROR) status = ProCrvcollinstrAlloc(PRO_CURVCOLL_ADD_ONE_INSTR, &instr);
        if (status == PRO_TK_NO_ERROR) status = ProSelectionToReference(edge_refs[0], &reference);
        if (status == PRO_TK_NO_ERROR) status = ProCrvcollinstrReferenceAdd(instr, reference);
        if (status == PRO_TK_NO_ERROR) status = ProCrvcollectionInstructionAdd(collection, instr);
        if (status == PRO_TK_NO_ERROR) status = ProElementCollectionSet(elem_curve_collection, collection);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_references, NULL, elem_curve_collection);
        CodexDebugStepStatusLine("chamfer_build_curve_collection", status, last_step, sizeof(last_step));
        if (status != PRO_TK_NO_ERROR) goto cleanup;
        reference = NULL;
        instr = NULL;
    }

    status = ProElementAlloc(PRO_E_RNDCH_RADII, &elem_radii);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_set, NULL, elem_radii);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_RNDCH_RADIUS, &elem_radius);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_radii, NULL, elem_radius);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_RNDCH_LEG1, &elem_leg1);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_radius, NULL, elem_leg1);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_RNDCH_LEG_TYPE, PRO_ROUND_RADIUS_TYPE_VALUE, &elem_leg_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_leg1, NULL, elem_leg_type);
    if (status == PRO_TK_NO_ERROR) status = CodexElementDouble(PRO_E_RNDCH_LEG_VALUE, safe_size, &elem_leg_value);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_leg1, NULL, elem_leg_value);
    CodexDebugStepStatusLine("chamfer_set_leg1", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    elem_leg_type = NULL;
    elem_leg_value = NULL;
    status = ProElementAlloc(PRO_E_RNDCH_LEG2, &elem_leg2);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_radius, NULL, elem_leg2);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_RNDCH_LEG_TYPE, PRO_ROUND_RADIUS_TYPE_VALUE, &elem_leg_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_leg2, NULL, elem_leg_type);
    if (status == PRO_TK_NO_ERROR) status = CodexElementDouble(PRO_E_RNDCH_LEG_VALUE, safe_size, &elem_leg_value);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_leg2, NULL, elem_leg_value);
    CodexDebugStepStatusLine("chamfer_set_leg2", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_RNDCH_ATTACH_TYPE, PRO_ROUND_ATTACHED, &elem_attach_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(feat_tree, NULL, elem_attach_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_RNDCH_TRANSITIONS, &elem_transitions);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(feat_tree, NULL, elem_transitions);
    CodexDebugStepStatusLine("chamfer_set_attach_and_transitions", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    CodexDebugStepStatusLine("chamfer_prepare_create", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureWithoptionsCreate(model_sel, feat_tree, opts, PRO_REGEN_NO_FLAGS, &created_feature, &errors);
    CodexDebugStepStatusLine("chamfer_create_attempt", status, last_step, sizeof(last_step));

cleanup:
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", last_step[0] != '\0' ? last_step : "; no debug generated");
    }
    if (reference != NULL) ProReferenceFree(&reference);
    if (instr != NULL) ProCrvcollinstrFree(instr);
    if (collection != NULL) ProCollectionFree(&collection);
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (feat_tree != NULL) ProElementFree(&feat_tree);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    for (i = 0; i < 4; ++i)
    {
        if (edge_refs[i] != NULL) ProSelectionFree(&edge_refs[i]);
    }
    return status;
}

static ProError CodexCreateCircleSketchProtrusionOnNamedPlanes(
    ProSolid solid,
    double diameter,
    double height,
    const wchar_t *place_plane_name,
    const wchar_t *orient_plane_name,
    int std_direction_value,
    int material_side_value,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    return CodexCreateSketchExtrudeFeature(
        solid,
        diameter,
        0.0,
        height,
        std_direction_value,
        material_side_value,
        0,
        PRO_FEAT_FIRST_FEAT,
        CodexBuildCircleSection,
        place_plane_name,
        orient_plane_name,
        "circle_on_named_planes",
        "build_circle_section",
        out_errors,
        debug_log,
        debug_log_size);
}

static ProError CodexCreateProfileJsonSketchCurveOnNamedPlanes(
    ProSolid solid,
    double height,
    const wchar_t *place_plane_name,
    const wchar_t *orient_plane_name,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    return CodexCreateSketchExtrudeFeature(
        solid,
        0.0,
        0.0,
        height,
        1,
        0,
        0,
        PRO_FEAT_FIRST_FEAT,
        CodexBuildProfileJsonSection,
        place_plane_name,
        orient_plane_name,
        "profile_json_on_named_planes",
        "build_profile_json_section",
        out_errors,
        debug_log,
        debug_log_size);
}

static ProError CodexCreateProfileJsonSketchOnlyFeatureOnNamedPlanes(
    ProSolid solid,
    const wchar_t *place_plane_name,
    const wchar_t *projection_place_plane_name,
    const wchar_t *orient_plane_name,
    ProFeature *out_sketch_feature,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status = PRO_TK_NO_ERROR;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProSelection place_plane_tree_sel = NULL;
    ProSelection orient_plane_tree_sel = NULL;
    ProSurface place_plane_surface = NULL;
    ProSurface orient_plane_surface = NULL;
    ProReference sketch_plane_ref = NULL;
    ProReference orient_plane_ref = NULL;
    ProMdl current_model = NULL;
    ProModelitem model_item;
    ProFeature sketch_feature;
    ProFeatureCreateOptions *opts = NULL;
    ProFeatureCreateOptions *redefine_opts = NULL;
    ProElement root = NULL;
    ProElement e_feature_type = NULL;
    ProElement e_curve_type = NULL;
    ProElement e_std_section = NULL;
    ProElement e_std_sec_setup_plane = NULL;
    ProElement e_std_sec_plane = NULL;
    ProElement e_std_sec_plane_view_dir = NULL;
    ProElement e_std_sec_plane_orient_dir = NULL;
    ProElement e_std_sec_plane_orient_ref = NULL;
    ProElement created_elemtree = NULL;
    ProElement sketch_element = NULL;
    ProSection section = NULL;
    ProElempath sketch_path = NULL;
    ProElempathItem path_items_nested[2];
    ProAsmcomppath comp_path;
    char stage_log[1024] = "";
    int projected_ref_ids[2] = {-1, -1};
    ProSelection proj_refs[1] = {NULL};
    double source_anchor_x = 0.0;
    double source_anchor_y = 0.0;
    int source_has_x = 0;
    int source_has_y = 0;
    double runtime_anchor_x = 0.0;
    double runtime_anchor_y = 0.0;
    int runtime_has_x = 0;
    int runtime_has_y = 0;

    memset(&errors, 0, sizeof(errors));
    memset(&sketch_feature, 0, sizeof(sketch_feature));
    memset(&comp_path, 0, sizeof(comp_path));
    if (out_errors != NULL) memset(out_errors, 0, sizeof(*out_errors));
    if (out_sketch_feature != NULL) memset(out_sketch_feature, 0, sizeof(*out_sketch_feature));

    CodexAppendDebugFile("mode=external_sketch_fixed_module_with_projection");
    CodexAppendDebugFile("feature_branch=profile_json_sketch_only_on_named_planes_with_projection");

    status = CodexFindNamedDatumPlaneReferenceSelection(solid, place_plane_name, &place_plane_sel, stage_log, sizeof(stage_log));
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "find_named_place_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFindNamedDatumPlaneReferenceSelection(solid, orient_plane_name, &orient_plane_sel, stage_log, sizeof(stage_log));
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "find_named_orient_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexSelectionToSurface(place_plane_sel, solid, &place_plane_surface);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_sec_plane_surface", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexSelectionToSurface(orient_plane_sel, solid, &orient_plane_surface);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_orient_plane_surface", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexCopySurfaceSelectionOfficial(solid, place_plane_surface, &place_plane_tree_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "copy_sec_plane_sel_official", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexCopySurfaceSelectionOfficial(solid, orient_plane_surface, &orient_plane_tree_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "copy_orient_plane_sel_official", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "alloc_root", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CURVE, &e_feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_feature_type_curve", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_CURVE_TYPE, PRO_CURVE_TYPE_SKETCHED, &e_curve_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_curve_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_curve_type_sketched", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_SECTION, &e_std_section);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "add_std_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &e_std_sec_setup_plane);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_section, NULL, e_std_sec_setup_plane);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "add_std_sec_setup_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(place_plane_tree_sel, &sketch_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_PLANE, &e_std_sec_plane);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(e_std_sec_plane, sketch_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, PRO_SEC_VIEW_DIR_SIDE_ONE, &e_std_sec_plane_view_dir);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_view_dir);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_view_dir", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, CodexPlaceholderOrientDirChoose(place_plane_sel, orient_plane_sel), &e_std_sec_plane_orient_dir);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_orient_dir);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_orient_dir", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(orient_plane_tree_sel, &orient_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_PLANE_ORIENT_REF, &e_std_sec_plane_orient_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(e_std_sec_plane_orient_ref, orient_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_orient_ref);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_orient_ref", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlCurrentGet(&current_model);
    if (status == PRO_TK_NO_ERROR) status = ProMdlToModelitem(current_model, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &sketch_feature, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "create_incomplete_sketch_feature", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureElemtreeExtract(&sketch_feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree);
    if (status == PRO_TK_NO_ERROR) status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR)
    {
        path_items_nested[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[0].path_item.elem_id = PRO_E_STD_SECTION;
        path_items_nested[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[1].path_item.elem_id = PRO_E_SKETCHER;
        status = ProElempathDataSet(sketch_path, path_items_nested, 2);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_sketch_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFindNamedProjectionPlaneSelection(solid, orient_plane_name, &proj_refs[0]);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "prepare_rectangle_proj_ref0", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProSectionEntityFromProjection(section, proj_refs[0], &projected_ref_ids[0]);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "project_polygon_ref0", status);
        CodexCheckpointDebug(stage_log);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexProjectSecondaryReferencePlane(
            solid,
            section,
            projection_place_plane_name != NULL ? projection_place_plane_name : place_plane_name,
            orient_plane_name,
            &projected_ref_ids[1]);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "prepare_rectangle_proj_ref1", status);
        CodexCheckpointDebug(stage_log);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "project_polygon_ref1", status);
        CodexCheckpointDebug(stage_log);
    }
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendText(stage_log, sizeof(stage_log), "; project_polygon_ref1_optional_skip");
        CodexCheckpointDebug(stage_log);
        status = PRO_TK_NO_ERROR;
    }

    status = CodexPopulateSectionForBuilder(section, CodexBuildProfileJsonSection, 0.0, 0.0);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "build_profile_json_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementSpecialvalueSet(sketch_element, (ProAppData)section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_sketch_section_back", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
    if (status == PRO_TK_NO_ERROR)
    {
        redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
        status = ProFeatureWithoptionsRedefine(&comp_path, &sketch_feature, created_elemtree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "redefine_sketch_feature", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    if (out_sketch_feature != NULL)
    {
        *out_sketch_feature = sketch_feature;
    }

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
    if (created_elemtree != NULL) ProFeatureElemtreeFree(&sketch_feature, created_elemtree);
    if (root != NULL) ProElementFree(&root);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    if (place_plane_tree_sel != NULL) ProSelectionFree(&place_plane_tree_sel);
    if (orient_plane_tree_sel != NULL) ProSelectionFree(&orient_plane_tree_sel);
    if (proj_refs[0] != NULL) ProSelectionFree(&proj_refs[0]);
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    return status;
}

static ProError CodexCreateSectionBuilderSketchOnlyFeatureOnNamedPlanes(
    ProSolid solid,
    const wchar_t *place_plane_name,
    const wchar_t *projection_place_plane_name,
    const wchar_t *orient_plane_name,
    CodexSectionBuilderFn section_builder,
    const wchar_t *feature_name,
    const char *mode_tag,
    ProFeature *out_sketch_feature,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status = PRO_TK_NO_ERROR;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProSelection place_plane_tree_sel = NULL;
    ProSelection orient_plane_tree_sel = NULL;
    ProSurface place_plane_surface = NULL;
    ProSurface orient_plane_surface = NULL;
    ProReference sketch_plane_ref = NULL;
    ProReference orient_plane_ref = NULL;
    ProMdl current_model = NULL;
    ProModelitem model_item;
    ProFeature sketch_feature;
    ProFeatureCreateOptions *opts = NULL;
    ProFeatureCreateOptions *redefine_opts = NULL;
    ProElement root = NULL;
    ProElement e_feature_type = NULL;
    ProElement e_curve_type = NULL;
    ProElement e_feature_name = NULL;
    ProElement e_std_section = NULL;
    ProElement e_std_sec_setup_plane = NULL;
    ProElement e_std_sec_plane = NULL;
    ProElement e_std_sec_plane_view_dir = NULL;
    ProElement e_std_sec_plane_orient_dir = NULL;
    ProElement e_std_sec_plane_orient_ref = NULL;
    ProElement created_elemtree = NULL;
    ProElement sketch_element = NULL;
    ProSection section = NULL;
    ProElempath sketch_path = NULL;
    ProElempathItem path_items_nested[2];
    ProAsmcomppath comp_path;
    char stage_log[1024] = "";
    int projected_ref_ids[2] = {-1, -1};
    ProSelection proj_refs[1] = {NULL};
    double source_anchor_x = 0.0;
    double source_anchor_y = 0.0;
    int source_has_x = 0;
    int source_has_y = 0;
    double runtime_anchor_x = 0.0;
    double runtime_anchor_y = 0.0;
    int runtime_has_x = 0;
    int runtime_has_y = 0;

    memset(&errors, 0, sizeof(errors));
    memset(&sketch_feature, 0, sizeof(sketch_feature));
    memset(&comp_path, 0, sizeof(comp_path));
    if (out_errors != NULL) memset(out_errors, 0, sizeof(*out_errors));
    if (out_sketch_feature != NULL) memset(out_sketch_feature, 0, sizeof(*out_sketch_feature));

    CodexAppendDebugFile("mode=external_sketch_section_builder");
    if (mode_tag != NULL && mode_tag[0] != '\0')
    {
        char mode_line[160];
        snprintf(mode_line, sizeof(mode_line), "feature_branch=%s", mode_tag);
        CodexAppendDebugFile(mode_line);
    }

    status = CodexFindNamedDatumPlaneReferenceSelection(solid, place_plane_name, &place_plane_sel, stage_log, sizeof(stage_log));
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "find_named_place_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFindNamedDatumPlaneReferenceSelection(solid, orient_plane_name, &orient_plane_sel, stage_log, sizeof(stage_log));
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "find_named_orient_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexSelectionToSurface(place_plane_sel, solid, &place_plane_surface);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_sec_plane_surface", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexSelectionToSurface(orient_plane_sel, solid, &orient_plane_surface);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_orient_plane_surface", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexCopySurfaceSelectionOfficial(solid, place_plane_surface, &place_plane_tree_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "copy_sec_plane_sel_official", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexCopySurfaceSelectionOfficial(solid, orient_plane_surface, &orient_plane_tree_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "copy_orient_plane_sel_official", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CURVE, &e_feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_feature_type_curve", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_CURVE_TYPE, PRO_CURVE_TYPE_SKETCHED, &e_curve_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_curve_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_curve_type_sketched", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    if (feature_name != NULL && feature_name[0] != L'\0')
    {
        status = ProElementAlloc(PRO_E_STD_FEATURE_NAME, &e_feature_name);
        if (status == PRO_TK_NO_ERROR) status = ProElementWstringSet(e_feature_name, (wchar_t *)feature_name);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_name);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_feature_name", status);
        CodexCheckpointDebug(stage_log);
        if (status != PRO_TK_NO_ERROR) goto cleanup;
    }

    status = ProElementAlloc(PRO_E_STD_SECTION, &e_std_section);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_section);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &e_std_sec_setup_plane);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_section, NULL, e_std_sec_setup_plane);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionToReference(place_plane_tree_sel, &sketch_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_PLANE, &e_std_sec_plane);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(e_std_sec_plane, sketch_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, PRO_SEC_VIEW_DIR_SIDE_ONE, &e_std_sec_plane_view_dir);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_view_dir);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, CodexPlaceholderOrientDirChoose(place_plane_sel, orient_plane_sel), &e_std_sec_plane_orient_dir);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_orient_dir);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionToReference(orient_plane_tree_sel, &orient_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_PLANE_ORIENT_REF, &e_std_sec_plane_orient_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(e_std_sec_plane_orient_ref, orient_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_orient_ref);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_section_setup", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlCurrentGet(&current_model);
    if (status == PRO_TK_NO_ERROR) status = ProMdlToModelitem(current_model, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &sketch_feature, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "create_incomplete_sketch_feature", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureElemtreeExtract(&sketch_feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree);
    if (status == PRO_TK_NO_ERROR) status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR)
    {
        path_items_nested[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[0].path_item.elem_id = PRO_E_STD_SECTION;
        path_items_nested[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[1].path_item.elem_id = PRO_E_SKETCHER;
        status = ProElempathDataSet(sketch_path, path_items_nested, 2);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_sketch_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;
    if (status == PRO_TK_NO_ERROR)
    {
        ProBoolean intent_manager_is_used = PRO_B_FALSE;
        ProError im_status = ProSectionIntentManagerModeGet(section, &intent_manager_is_used);
        char im_line[192];
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_section_intent_manager_mode", im_status);
        CodexCheckpointDebug(stage_log);
        snprintf(
            im_line,
            sizeof(im_line),
            "section_intent_manager_mode=%s",
            (im_status == PRO_TK_NO_ERROR && intent_manager_is_used == PRO_B_TRUE) ? "ON" : "OFF");
        CodexAppendDebugFile(im_line);
        if (im_status == PRO_TK_NO_ERROR && intent_manager_is_used == PRO_B_TRUE)
        {
            status = ProSectionIntentManagerModeSet(section, PRO_B_FALSE);
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "disable_section_intent_manager_mode", status);
            CodexCheckpointDebug(stage_log);
            if (status != PRO_TK_NO_ERROR) goto cleanup;

            intent_manager_is_used = PRO_B_TRUE;
            im_status = ProSectionIntentManagerModeGet(section, &intent_manager_is_used);
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "recheck_section_intent_manager_mode", im_status);
            CodexCheckpointDebug(stage_log);
            snprintf(
                im_line,
                sizeof(im_line),
                "section_intent_manager_mode_after_disable=%s",
                (im_status == PRO_TK_NO_ERROR && intent_manager_is_used == PRO_B_TRUE) ? "ON" : "OFF");
            CodexAppendDebugFile(im_line);
        }

        status = ProSectionEpsilonSet(section, 1.0e-9);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_sketch_section_epsilon", status);
        CodexCheckpointDebug(stage_log);
        if (status != PRO_TK_NO_ERROR) goto cleanup;
    }

    if (section_builder == CodexBuildHelicalPathSectionFromSplitJson ||
        section_builder == CodexBuildHelicalPathSection ||
        section_builder == CodexBuildHelicalProfileSectionFromSplitJson)
    {
        status = CodexFindNamedProjectionPlaneSelection(solid, orient_plane_name, &proj_refs[0]);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "prepare_helical_proj_ref0", status);
        CodexCheckpointDebug(stage_log);
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProSectionEntityFromProjection(section, proj_refs[0], &projected_ref_ids[0]);
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "project_helical_ref0", status);
            CodexCheckpointDebug(stage_log);
        }
        if (status == PRO_TK_NO_ERROR)
        {
            status = CodexProjectSecondaryReferencePlane(
                solid,
                section,
                projection_place_plane_name != NULL ? projection_place_plane_name : place_plane_name,
                orient_plane_name,
                &projected_ref_ids[1]);
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "project_helical_ref1", status);
            CodexCheckpointDebug(stage_log);
        }
        if (status != PRO_TK_NO_ERROR)
        {
            CodexAppendText(stage_log, sizeof(stage_log), "; helical_seed_projection_optional_skip");
            CodexCheckpointDebug(stage_log);
            status = PRO_TK_NO_ERROR;
        }

        if (projected_ref_ids[0] >= 0 || projected_ref_ids[1] >= 0)
        {
            int proj_index;
            for (proj_index = 0; proj_index < 2; ++proj_index)
            {
                int entity_id = projected_ref_ids[proj_index];
                Pro2dEntdef *projected_entity = NULL;
                if (entity_id < 0)
                {
                    continue;
                }
                if (ProSectionEntityGet(section, entity_id, &projected_entity) != PRO_TK_NO_ERROR || projected_entity == NULL)
                {
                    continue;
                }
                if (projected_entity->type == PRO_2D_LINE || projected_entity->type == PRO_2D_CENTER_LINE)
                {
                    Pro2dLinedef *line = (Pro2dLinedef *)projected_entity;
                    if (!runtime_has_x && fabs(line->end1[0] - line->end2[0]) <= 1e-6)
                    {
                        runtime_anchor_x = line->end1[0];
                        runtime_has_x = 1;
                    }
                    if (!runtime_has_y && fabs(line->end1[1] - line->end2[1]) <= 1e-6)
                    {
                        runtime_anchor_y = line->end1[1];
                        runtime_has_y = 1;
                    }
                }
            }
        }

        if (section_builder == CodexBuildHelicalPathSectionFromSplitJson)
        {
            CodexSetOpenPathProjectionContext(1, projected_ref_ids[0], projected_ref_ids[1], 0.0, 0.0);
            {
                char anchor_line[224];
                snprintf(
                    anchor_line,
                    sizeof(anchor_line),
                    "helical_seed_projection_mode=enabled_runtime_refs_only;runtime=(%.6f,%.6f)",
                    runtime_anchor_x,
                    runtime_anchor_y);
                CodexAppendDebugFile(anchor_line);
            }
        }
        else if (section_builder == CodexBuildHelicalProfileSectionFromSplitJson)
        {
            CodexSetClosedProfileProjectionContext(1, projected_ref_ids[0], projected_ref_ids[1]);
            CodexAppendDebugFile("helical_profile_projection_mode=enabled_runtime_refs_only");
        }
        else if ((source_has_x && runtime_has_x) || (source_has_y && runtime_has_y))
        {
            double dx = (source_has_x && runtime_has_x) ? (runtime_anchor_x - source_anchor_x) : 0.0;
            double dy = (source_has_y && runtime_has_y) ? (runtime_anchor_y - source_anchor_y) : 0.0;
            CodexSetOpenPathProjectionContext(1, projected_ref_ids[0], projected_ref_ids[1], dx, dy);
            {
                char anchor_line[224];
                snprintf(
                    anchor_line,
                    sizeof(anchor_line),
                    "helical_seed_projection_mode=enabled;source=(%.6f,%.6f);runtime=(%.6f,%.6f);delta=(%.6f,%.6f)",
                    source_anchor_x,
                    source_anchor_y,
                    runtime_anchor_x,
                    runtime_anchor_y,
                    dx,
                    dy);
                CodexAppendDebugFile(anchor_line);
            }
        }
        else
        {
            CodexSetOpenPathProjectionContext(1, projected_ref_ids[0], projected_ref_ids[1], 0.0, 0.0);
            CodexAppendDebugFile("helical_seed_projection_mode=enabled_no_anchor_shift");
        }
    }
    else
    {
        CodexAppendDebugFile("helical_seed_projection_mode=disabled");
    }

    status = CodexPopulateSectionForBuilder(section, section_builder, 0.0, 0.0);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "populate_seed_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementSpecialvalueSet(sketch_element, (ProAppData)section);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
    if (status == PRO_TK_NO_ERROR)
    {
        redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
        status = ProFeatureWithoptionsRedefine(&comp_path, &sketch_feature, created_elemtree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "redefine_sketch_feature", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    if (out_sketch_feature != NULL)
    {
        *out_sketch_feature = sketch_feature;
    }

    if (mode_tag != NULL)
    {
        if (strcmp(mode_tag, "helical_path_seed_sketch") == 0)
        {
            g_codex_last_helical_path_feature_id = sketch_feature.id;
        }
        else if (strcmp(mode_tag, "helical_profile_seed_sketch") == 0)
        {
            g_codex_last_helical_profile_feature_id = sketch_feature.id;
        }
    }

cleanup:
    CodexSetOpenPathProjectionContext(0, -1, -1, 0.0, 0.0);
    CodexSetClosedProfileProjectionContext(0, -1, -1);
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
    if (created_elemtree != NULL) ProFeatureElemtreeFree(&sketch_feature, created_elemtree);
    if (root != NULL) ProElementFree(&root);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    if (place_plane_tree_sel != NULL) ProSelectionFree(&place_plane_tree_sel);
    if (orient_plane_tree_sel != NULL) ProSelectionFree(&orient_plane_tree_sel);
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    if (proj_refs[0] != NULL) ProSelectionFree(&proj_refs[0]);
    return status;
}

static ProError CodexCreateHelicalSeedSketchesFromLoadedJson(
    ProSolid solid,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status = PRO_TK_NO_ERROR;
    ProErrorlist local_errors;
    ProFeature path_sketch;
    ProFeature profile_sketch;
    wchar_t place_plane_name[PRO_NAME_SIZE];
    wchar_t orient_plane_name[PRO_NAME_SIZE];
    wchar_t path_feature_name[PRO_NAME_SIZE];
    wchar_t profile_feature_name[PRO_NAME_SIZE];
    char path_log[768] = "";
    char profile_log[768] = "";

    memset(&local_errors, 0, sizeof(local_errors));
    memset(&path_sketch, 0, sizeof(path_sketch));
    memset(&profile_sketch, 0, sizeof(profile_sketch));
    if (out_errors != NULL) memset(out_errors, 0, sizeof(*out_errors));

    ProStringToWstring(place_plane_name, "RIGHT");
    ProStringToWstring(orient_plane_name, "FRONT");
    ProStringToWstring(path_feature_name, "CDEX_HELICAL_PATH_SKETCH");
    ProStringToWstring(profile_feature_name, "CDEX_HELICAL_PROFILE_SKETCH");

    status = CodexCreateSectionBuilderSketchOnlyFeatureOnNamedPlanes(
        solid,
        place_plane_name,
        place_plane_name,
        orient_plane_name,
        CodexBuildHelicalPathSection,
        path_feature_name,
        "helical_path_seed_sketch",
        &path_sketch,
        &local_errors,
        path_log,
        sizeof(path_log));
    if (status == PRO_TK_NO_ERROR)
    {
        memset(&local_errors, 0, sizeof(local_errors));
        status = CodexCreateSectionBuilderSketchOnlyFeatureOnNamedPlanes(
            solid,
            place_plane_name,
            place_plane_name,
            orient_plane_name,
            CodexBuildHelicalProfileSection,
            profile_feature_name,
            "helical_profile_seed_sketch",
            &profile_sketch,
            &local_errors,
            profile_log,
            sizeof(profile_log));
    }

    if (out_errors != NULL && local_errors.error_number > 0)
    {
        out_errors->error_number = local_errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "path=[%s]; profile=[%s]", path_log, profile_log);
    }
    return status;
}

static ProError CodexCreateHelicalSeedSweepContextFromLoadedProfiles(
    ProSolid solid,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status = PRO_TK_NO_ERROR;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProSelection axis_sel = NULL;
    ProSelection proj_refs[1] = {NULL};
    ProModelitem model_item;
    ProFeature feature;
    ProFeatureCreateOptions *opts = NULL;
    ProFeatureCreateOptions *redefine_opts = NULL;
    ProElement root = NULL;
    ProElement elem = NULL;
    ProElement frame_comp = NULL;
    ProElement frame_traj_arr = NULL;
    ProElement frame_traj = NULL;
    ProElement frame_traj_select = NULL;
    ProElement frame_curve_collection = NULL;
    ProElement frame_setup = NULL;
    ProElement profile_comp = NULL;
    ProElement profile_section = NULL;
    ProElement profile_sec_type = NULL;
    ProElement path_comp = NULL;
    ProElement path_setup = NULL;
    ProElement sweep_attr = NULL;
    ProElement created_elemtree = NULL;
    ProElement created_elemtree_after_path = NULL;
    ProElement sketch_element = NULL;
    ProElempath sketch_path = NULL;
    ProElempathItem sketch_path_items[2];
    ProSection section = NULL;
    ProAsmcomppath comp_path;
    ProCollection traj_collection = NULL;
    ProCrvcollinstr traj_instr = NULL;
    ProReference traj_ref = NULL;
    wchar_t feature_name[PRO_NAME_SIZE];
    wchar_t place_plane_name[PRO_NAME_SIZE];
    wchar_t orient_plane_name[PRO_NAME_SIZE];
    int axis_feature_id = -1;
    int projected_ref_ids[3] = {-1, -1, -1};
    int orient_dir_value = PRO_SEC_ORIENT_DIR_UP;
    char stage_log[2048] = "";

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&model_item, 0, sizeof(model_item));
    memset(&comp_path, 0, sizeof(comp_path));
    if (out_errors != NULL) memset(out_errors, 0, sizeof(*out_errors));

    ProStringToWstring(feature_name, "CDEX_HELICAL_SEED_SWEEP");
    ProStringToWstring(place_plane_name, "RIGHT");
    ProStringToWstring(orient_plane_name, "FRONT");

    CodexAppendDebugFile("mode=helical_seed_sweep_context");
    CodexAppendDebugFile("feature_branch=helical_path_spine_section");

    status = CodexFindNamedSurfaceSelection(solid, place_plane_name, &place_plane_sel);
    if (status == PRO_TK_NO_ERROR) status = CodexFindNamedSurfaceSelection(solid, orient_plane_name, &orient_plane_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_seed_find_planes", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    orient_dir_value = CodexPlaceholderOrientDirChoose(place_plane_sel, orient_plane_sel);

    status = CodexCreateDatumAxisFromNamedPlanes(solid, L"RIGHT", L"FRONT", &axis_feature_id);
    if (status == PRO_TK_NO_ERROR) status = CodexFindAxisSelectionFromFeatureId(solid, axis_feature_id, &axis_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_seed_find_axis", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CUT, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEATURE_FORM, PRO_SWEEP, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_SWEEP_TYPE, PRO_SWEEP_TYPE_MULTI_TRAJ, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_FEATURE_NAME, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementWstringSet(elem, feature_name);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_seed_root", status);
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
    if (status == PRO_TK_NO_ERROR) status = ProSelectionToReference(axis_sel, &traj_ref);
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
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_seed_frame_comp", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_HLSWP_SWP_SECTION, &path_comp);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, path_comp);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_METHOD, PRO_SEC_SKETCH, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(path_comp, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &path_setup);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(path_comp, NULL, path_setup);
    if (status == PRO_TK_NO_ERROR) status = CodexElementSelection(PRO_E_STD_SEC_PLANE, place_plane_sel, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(path_setup, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, PRO_SEC_VIEW_DIR_SIDE_ONE, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(path_setup, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, orient_dir_value, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(path_setup, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementSelection(PRO_E_STD_SEC_PLANE_ORIENT_REF, orient_plane_sel, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(path_setup, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_seed_path_setup", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_EXT_SURF_CUT_SOLID_TYPE, 917, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_REMOVE_MATERIAL, 916, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEAT_FORM_IS_THIN, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_MATRLSIDE, 2, &elem);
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
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_seed_profile_setup", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_seed_create_incomplete", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureElemtreeExtract(&feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree);
    if (status == PRO_TK_NO_ERROR) status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR)
    {
        sketch_path_items[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        sketch_path_items[0].path_item.elem_id = PRO_E_HLSWP_SWP_SECTION;
        sketch_path_items[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        sketch_path_items[1].path_item.elem_id = PRO_E_SKETCHER;
        status = ProElempathDataSet(sketch_path, sketch_path_items, 2);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_path_spine_get_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFindNamedProjectionPlaneSelection(solid, orient_plane_name, &proj_refs[0]);
    if (status == PRO_TK_NO_ERROR) status = ProSectionEntityFromProjection(section, proj_refs[0], &projected_ref_ids[0]);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendText(stage_log, sizeof(stage_log), "; helical_path_spine_proj0_skip");
        status = PRO_TK_NO_ERROR;
    }
    if (axis_sel != NULL)
    {
        ProError axis_proj_status = ProSectionEntityFromProjection(section, axis_sel, &projected_ref_ids[2]);
        if (axis_proj_status != PRO_TK_NO_ERROR)
        {
            CodexAppendText(stage_log, sizeof(stage_log), "; helical_path_spine_axis_proj_skip");
        }
    }
    {
        int entity_index;
        int first_line_only_added = 0;
        CodexOpenPathSeedData seed;
        CodexOpenPathSeedDataInit(&seed);
        for (entity_index = 0; entity_index < g_codex_helical_path_section_profile.entity_count && status == PRO_TK_NO_ERROR; ++entity_index)
        {
            const CodexRevolveSectionEntity *entity = &g_codex_helical_path_section_profile.entities[entity_index];
            int entity_id = -1;
            if (entity->projection == 1)
            {
                continue;
            }
            if (entity->kind == CODEX_REVOLVE_ENTITY_LINE || entity->kind == CODEX_REVOLVE_ENTITY_CENTERLINE)
            {
                if (first_line_only_added)
                {
                    continue;
                }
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
                    first_line_only_added = 1;
                    CodexAppendDebugFile("helical_path_spine_test_mode=first_line_only");
                }
            }
        }
        if (status == PRO_TK_NO_ERROR) status = CodexAddOpenPathSweepSpineDimensions(section, &seed, "helical_path_spine");
        if (status == PRO_TK_NO_ERROR) status = CodexFinalizeOpenPathSectionRegenerateOnlyWithTrace("helical_path_spine", section, stage_log, sizeof(stage_log));
    }
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueSet(sketch_element, (ProAppData)section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_path_spine_define", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
    if (status == PRO_TK_NO_ERROR) redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsRedefine(&comp_path, &feature, created_elemtree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_path_spine_redefine", status);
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
    if (created_elemtree_after_path != NULL) ProFeatureElemtreeFree(&feature, created_elemtree_after_path);
    if (created_elemtree != NULL) ProFeatureElemtreeFree(&feature, created_elemtree);
    if (root != NULL) ProElementFree(&root);
    if (axis_sel != NULL) ProSelectionFree(&axis_sel);
    if (proj_refs[0] != NULL) ProSelectionFree(&proj_refs[0]);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    return status;
}

static ProError CodexCreateHelicalSeedSketchesFromJsonFiles(
    ProSolid solid,
    const char *path_json_file,
    const char *profile_json_file,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProErrorlist local_errors;
    ProFeature path_sketch;
    ProFeature profile_sketch;
    int axis_feature_id = -1;
    wchar_t place_plane_name[PRO_NAME_SIZE];
    wchar_t orient_plane_name[PRO_NAME_SIZE];
    wchar_t path_feature_name[PRO_NAME_SIZE];
    wchar_t profile_feature_name[PRO_NAME_SIZE];
    char load_log[768] = "";
    char build_log[768] = "";
    char axis_log[256] = "";
    char path_log[768] = "";
    char profile_log[768] = "";

    status = CodexLoadHelicalSeedSketchProfilesFromFiles(path_json_file, profile_json_file, load_log, sizeof(load_log));
    if (status == PRO_TK_NO_ERROR)
    {
        memset(&local_errors, 0, sizeof(local_errors));
        memset(&path_sketch, 0, sizeof(path_sketch));
        memset(&profile_sketch, 0, sizeof(profile_sketch));
        ProStringToWstring(place_plane_name, "RIGHT");
        ProStringToWstring(orient_plane_name, "FRONT");
        ProStringToWstring(path_feature_name, "CDEX_HELICAL_PATH_SKETCH");
        ProStringToWstring(profile_feature_name, "CDEX_HELICAL_PROFILE_SKETCH");

        status = CodexCreateDatumAxisFromNamedPlanes(solid, place_plane_name, orient_plane_name, &axis_feature_id);
        if (status == PRO_TK_NO_ERROR)
        {
            snprintf(axis_log, sizeof(axis_log), "axis=[feature_id=%d;planes=RIGHT+FRONT]", axis_feature_id);
        }
        else
        {
            snprintf(axis_log, sizeof(axis_log), "axis_create_failed=%d(%s)", status, CodexErrorLabel(status));
        }

        if (status == PRO_TK_NO_ERROR)
        {
            memset(&local_errors, 0, sizeof(local_errors));
            status = CodexCreateSectionBuilderSketchOnlyFeatureOnNamedPlanes(
                solid,
                place_plane_name,
                place_plane_name,
                orient_plane_name,
                CodexBuildHelicalPathSectionFromSplitJson,
                path_feature_name,
                "helical_path_seed_sketch",
                &path_sketch,
                &local_errors,
                path_log,
                sizeof(path_log));
        }

        if (out_errors != NULL && local_errors.error_number > 0)
        {
            out_errors->error_number = local_errors.error_number;
            out_errors->error_list = NULL;
        }
        if (status == PRO_TK_NO_ERROR)
        {
            if (g_codex_helical_profile_section_loaded)
            {
                memset(&local_errors, 0, sizeof(local_errors));
                status = CodexCreateSectionBuilderSketchOnlyFeatureOnNamedPlanes(
                    solid,
                    place_plane_name,
                    place_plane_name,
                    orient_plane_name,
                    CodexBuildHelicalProfileSectionFromSplitJson,
                    profile_feature_name,
                    "helical_profile_seed_sketch",
                    &profile_sketch,
                    &local_errors,
                    profile_log,
                    sizeof(profile_log));
                if (out_errors != NULL && local_errors.error_number > 0)
                {
                    out_errors->error_number = local_errors.error_number;
                    out_errors->error_list = NULL;
                }
            }
        }
        if (status == PRO_TK_NO_ERROR)
        {
            if (g_codex_helical_profile_section_loaded)
            {
                snprintf(build_log, sizeof(build_log), "%s; path=[%s]; profile=[%s]", axis_log, path_log, profile_log);
            }
            else
            {
                snprintf(build_log, sizeof(build_log), "%s; path=[%s]; profile=[skipped]", axis_log, path_log);
            }
        }
        else
        {
            if (axis_log[0] != '\0' || path_log[0] != '\0')
            {
                if (profile_log[0] != '\0')
                {
                    snprintf(build_log, sizeof(build_log), "%s; path=[%s]; profile=[%s]", axis_log, path_log, profile_log);
                }
                else
                {
                    if (path_log[0] != '\0')
                    {
                        snprintf(build_log, sizeof(build_log), "%s; path=[%s]", axis_log, path_log);
                    }
                    else
                    {
                        snprintf(build_log, sizeof(build_log), "%s", axis_log);
                    }
                }
            }
        }
    }

    if (debug_log != NULL && debug_log_size > 0)
    {
        if (load_log[0] != '\0' && build_log[0] != '\0')
        {
            snprintf(debug_log, debug_log_size, "load=[%s]; build=[%s]", load_log, build_log);
        }
        else if (load_log[0] != '\0')
        {
            snprintf(debug_log, debug_log_size, "%s", load_log);
        }
        else
        {
            snprintf(debug_log, debug_log_size, "%s", build_log);
        }
    }

    CodexClearLoadedHelicalSeedSketchJson();
    return status;
}

static ProError CodexCreateIndependentOpenSectionFromJsonFile(
    const char *json_file,
    const char *section_name_utf8,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status = PRO_TK_NO_ERROR;
    wchar_t section_name_w[PRO_NAME_SIZE];
    wchar_t wmacro[PRO_PATH_SIZE];
    char load_log[768] = "";
    char build_log[768] = "";
    char macro_log[256] = "";
    char macro_cmd[PRO_PATH_SIZE] = "";
    char resolved_name[PRO_NAME_SIZE] = "";
    const char *base = NULL;
    const char *dot = NULL;
    int wide_len;

    if (json_file == NULL || json_file[0] == '\0')
    {
        return PRO_TK_BAD_INPUTS;
    }

    status = CodexLoadRevolveSectionJsonFromFile(json_file, load_log, sizeof(load_log));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    if (section_name_utf8 != NULL && section_name_utf8[0] != '\0')
    {
        strncpy(resolved_name, section_name_utf8, sizeof(resolved_name) - 1);
        resolved_name[sizeof(resolved_name) - 1] = '\0';
    }
    else
    {
        const char *slash_a = strrchr(json_file, '\\');
        const char *slash_b = strrchr(json_file, '/');
        base = slash_a != NULL ? slash_a + 1 : (slash_b != NULL ? slash_b + 1 : json_file);
        dot = strrchr(base, '.');
        if (dot != NULL && dot > base)
        {
            size_t stem_len = (size_t)(dot - base);
            if (stem_len >= sizeof(resolved_name))
            {
                stem_len = sizeof(resolved_name) - 1;
            }
            strncpy(resolved_name, base, stem_len);
            resolved_name[stem_len] = '\0';
        }
        else
        {
            strncpy(resolved_name, "code_section", sizeof(resolved_name) - 1);
            resolved_name[sizeof(resolved_name) - 1] = '\0';
        }
    }

    memset(section_name_w, 0, sizeof(section_name_w));
    wide_len = MultiByteToWideChar(CP_UTF8, 0, resolved_name, -1, section_name_w, (int)(sizeof(section_name_w) / sizeof(section_name_w[0])));
    if (wide_len <= 0)
    {
        status = PRO_TK_BAD_INPUTS;
        goto cleanup;
    }

    status = CodexCreateIndependentOpenSectionModel(&g_codex_revolve_section_profile, section_name_w, build_log, sizeof(build_log));
    if (status == PRO_TK_NO_ERROR)
    {
        ProError macro_status;
        ProError macro_exec_status;
        snprintf(macro_cmd, sizeof(macro_cmd), "#MODE;#SKETCHER;#SEARCH/RETR;#IN SESSION;#%s.SEC;", resolved_name);
        memset(wmacro, 0, sizeof(wmacro));
        ProStringToWstring(wmacro, macro_cmd);
        macro_status = ProMacroLoad(wmacro);
        if (macro_status == PRO_TK_NO_ERROR)
        {
            macro_exec_status = ProMacroExecute();
        }
        else
        {
            macro_exec_status = macro_status;
        }
        snprintf(
            macro_log,
            sizeof(macro_log),
            "open_gui_macro_load=%d(%s);open_gui_macro_exec=%d(%s);cmd=%s",
            macro_status,
            CodexErrorLabel(macro_status),
            macro_exec_status,
            CodexErrorLabel(macro_exec_status),
            macro_cmd);
        if (macro_status != PRO_TK_NO_ERROR || macro_exec_status != PRO_TK_NO_ERROR)
        {
            status = (macro_status != PRO_TK_NO_ERROR) ? macro_status : macro_exec_status;
        }
    }

cleanup:
    if (debug_log != NULL && debug_log_size > 0)
    {
        if (load_log[0] != '\0' && build_log[0] != '\0' && macro_log[0] != '\0')
        {
            snprintf(debug_log, debug_log_size, "load=[%s]; build=[%s]; macro=[%s]", load_log, build_log, macro_log);
        }
        else if (load_log[0] != '\0' && build_log[0] != '\0')
        {
            snprintf(debug_log, debug_log_size, "load=[%s]; build=[%s]", load_log, build_log);
        }
        else if (build_log[0] != '\0' && macro_log[0] != '\0')
        {
            snprintf(debug_log, debug_log_size, "build=[%s]; macro=[%s]", build_log, macro_log);
        }
        else if (load_log[0] != '\0')
        {
            snprintf(debug_log, debug_log_size, "%s", load_log);
        }
        else if (macro_log[0] != '\0')
        {
            snprintf(debug_log, debug_log_size, "%s", macro_log);
        }
        else
        {
            snprintf(debug_log, debug_log_size, "%s", build_log);
        }
    }
    CodexClearLoadedRevolveSectionJson();
    return status;
}

static ProError CodexCreateProfileJsonSketchCutOnNamedPlanes(
    ProSolid solid,
    double height,
    const wchar_t *place_plane_name,
    const wchar_t *projection_place_plane_name,
    const wchar_t *orient_plane_name,
    int std_direction_value,
    int material_side_value,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProErrorlist sketch_errors;
    ProFeature sketch_feature;
    char sketch_log[768] = "";
    char cut_log[768] = "";

    memset(&sketch_errors, 0, sizeof(sketch_errors));
    memset(&sketch_feature, 0, sizeof(sketch_feature));
    if (out_errors != NULL) memset(out_errors, 0, sizeof(*out_errors));

    status = CodexCreateProfileJsonSketchOnlyFeatureOnNamedPlanes(
        solid,
        place_plane_name,
        projection_place_plane_name,
        orient_plane_name,
        &sketch_feature,
        &sketch_errors,
        sketch_log,
        sizeof(sketch_log));
    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexCreateExternalSketchCut(
            solid,
            &sketch_feature,
            height,
            std_direction_value,
            material_side_value,
            out_errors,
            cut_log,
            sizeof(cut_log));
    }
    else if (out_errors != NULL && sketch_errors.error_number > 0)
    {
        out_errors->error_number = sketch_errors.error_number;
        out_errors->error_list = NULL;
    }

    if (debug_log != NULL && debug_log_size > 0)
    {
        if (status == PRO_TK_NO_ERROR)
        {
            if (sketch_log[0] != '\0' && cut_log[0] != '\0')
            {
                snprintf(debug_log, debug_log_size, "%s; sketch_pipeline=%s", cut_log, sketch_log);
            }
            else
            {
                snprintf(debug_log, debug_log_size, "%s", cut_log[0] != '\0' ? cut_log : sketch_log);
            }
        }
        else
        {
            if (sketch_log[0] != '\0' && cut_log[0] != '\0')
            {
                snprintf(debug_log, debug_log_size, "%s; cut_pipeline=%s", sketch_log, cut_log);
            }
            else
            {
                snprintf(debug_log, debug_log_size, "%s", sketch_log[0] != '\0' ? sketch_log : cut_log);
            }
        }
    }

    return status;
}

static ProError CodexCreateCylinderFeature(
    ProSolid solid,
    double diameter,
    double height,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    return CodexCreateSketchExtrudeFeature(
        solid,
        diameter,
        0.0,
        height,
        1,
        0,
        0,
        PRO_FEAT_FIRST_FEAT,
        CodexBuildCircleSection,
        NULL,
        NULL,
        "cylinder",
        "build_cylinder_section",
        out_errors,
        debug_log,
        debug_log_size);
}

static ProError CodexCreateHexPrismFeature(
    ProSolid solid,
    double size,
    double height,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    return CodexCreateSketchExtrudeFeature(
        solid,
        size,
        0.0,
        height,
        1,
        0,
        0,
        PRO_FEAT_FIRST_FEAT,
        CodexBuildHexagonSection,
        NULL,
        NULL,
        "hex_prism",
        "build_hexagon_section",
        out_errors,
        debug_log,
        debug_log_size);
}

static ProError CodexCreateLPrismFeature(
    ProSolid solid,
    double length,
    double width,
    double height,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    return CodexCreateSketchExtrudeFeature(
        solid,
        length,
        width,
        height,
        1,
        0,
        0,
        PRO_FEAT_FIRST_FEAT,
        CodexBuildLSection,
        NULL,
        NULL,
        "l_prism",
        "build_l_section",
        out_errors,
        debug_log,
        debug_log_size);
}

static ProError CodexCreateBracketFeature(
    ProSolid solid,
    double length,
    double width,
    double height,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    return CodexCreateSketchExtrudeFeature(
        solid,
        length,
        width,
        height,
        1,
        0,
        0,
        PRO_FEAT_FIRST_FEAT,
        CodexBuildBracketSection,
        NULL,
        NULL,
        "bracket",
        "build_bracket_section",
        out_errors,
        debug_log,
        debug_log_size);
}

static ProError CodexCreateBracketSecondFeaturePlaceholder(
    ProSolid solid,
    double length,
    double width,
    double height,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProMdl current_model = NULL;
    ProModelitem model_item;
    ProFeature feature;
    ProFeatureCreateOptions *opts = NULL;
    ProFeatureCreateOptions *redefine_opts = NULL;
    ProElement root = NULL;
    ProElement e_feature_type = NULL;
    ProElement e_feature_form = NULL;
    ProElement e_ext_surf_cut_solid_type = NULL;
    ProElement e_remove_material = NULL;
    ProElement e_std_ext_depth = NULL;
    ProElement e_ext_depth_from = NULL;
    ProElement e_ext_depth_from_type = NULL;
    ProElement e_ext_depth_from_value = NULL;
    ProElement e_ext_depth_to = NULL;
    ProElement e_ext_depth_to_type = NULL;
    ProElement e_ext_depth_to_value = NULL;
    ProElement e_std_section = NULL;
    ProElement e_std_sec_setup_plane = NULL;
    ProElement created_elemtree = NULL;
    ProElement sketch_element = NULL;
    ProElempath sketch_path = NULL;
    ProElempathItem path_items_nested[2];
    ProSection cur_sec = NULL;
    ProAsmcomppath comp_path;
    ProAsmcomppath *comp_path_ptr = NULL;
    char last_step[192] = "";
    char mode_line[160];
    char context_line[320];
    char solid_name_a[PRO_NAME_SIZE] = "";
    ProMdlType solid_type = PRO_MDL_UNUSED;
    ProMdlName solid_name;
    ProMdl owner = NULL;
    ProModelitem place_item;
    ProModelitem orient_item;
    CodexFeaturePresenceContext feature_context;
    double depth_value = 8.0;
    double rect_length = 20.0;
    double rect_width = 12.0;
    int orient_dir = PRO_SEC_ORIENT_DIR_UP;

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&comp_path, 0, sizeof(comp_path));
    memset(&place_item, 0, sizeof(place_item));
    memset(&orient_item, 0, sizeof(orient_item));
    memset(&feature_context, 0, sizeof(feature_context));
    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }

    CodexComputeBracketSecondaryProfile(length, width, height, &rect_length, &rect_width, &depth_value);

    snprintf(mode_line, sizeof(mode_line), "mode=official_second_feature_placeholder");
    CodexAppendDebugFile(mode_line);
    snprintf(mode_line, sizeof(mode_line), "feature_branch=second_placeholder; rect=%.3fx%.3f; depth=%.3f", rect_length, rect_width, depth_value);
    CodexAppendDebugFile(mode_line);

    status = CodexFindModelPlaneSurfaceSelections(solid, &place_plane_sel, &orient_plane_sel);
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProMdlTypeGet((ProMdl)solid, &solid_type);
    if (status == PRO_TK_NO_ERROR) status = ProMdlNameGet((ProMdl)solid, solid_name);
    if (status == PRO_TK_NO_ERROR) ProWstringToString(solid_name_a, solid_name);
    snprintf(
        context_line,
        sizeof(context_line),
        "second_placeholder_context_solid=status:%d(%s);type:%d;name:%s",
        status,
        CodexErrorLabel(status),
        (int)solid_type,
        solid_name_a[0] != '\0' ? solid_name_a : "(unknown)");
    CodexAppendDebugFile(context_line);
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    orient_dir = CodexPlaceholderOrientDirChoose(place_plane_sel, orient_plane_sel);

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    CodexDebugStepStatusLine("second_placeholder_alloc_root", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_FEATURE_TYPE, &e_feature_type);
    CodexDebugStepStatusLine("second_placeholder_set_feature_type_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_feature_type, PRO_FEAT_PROTRUSION);
    CodexDebugStepStatusLine("second_placeholder_set_feature_type_value", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_type);
    CodexDebugStepStatusLine("second_placeholder_set_feature_type_add", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_FEATURE_FORM, &e_feature_form);
    CodexDebugStepStatusLine("second_placeholder_set_feature_form_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_feature_form, PRO_EXTRUDE);
    CodexDebugStepStatusLine("second_placeholder_set_feature_form_value", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_form);
    CodexDebugStepStatusLine("second_placeholder_set_feature_form_add", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_SURF_CUT_SOLID_TYPE, &e_ext_surf_cut_solid_type);
    CodexDebugStepStatusLine("second_placeholder_set_solid_type_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_ext_surf_cut_solid_type, PRO_EXT_FEAT_TYPE_SOLID);
    CodexDebugStepStatusLine("second_placeholder_set_solid_type_value", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_ext_surf_cut_solid_type);
    CodexDebugStepStatusLine("second_placeholder_set_solid_type_add", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_REMOVE_MATERIAL, &e_remove_material);
    CodexDebugStepStatusLine("second_placeholder_set_material_side_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_remove_material, PRO_EXT_MATERIAL_ADD);
    CodexDebugStepStatusLine("second_placeholder_set_material_side_value", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_remove_material);
    CodexDebugStepStatusLine("second_placeholder_set_material_side_add", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SECTION, &e_std_section);
    CodexDebugStepStatusLine("second_placeholder_add_std_section_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_section);
    CodexDebugStepStatusLine("second_placeholder_add_std_section_add", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &e_std_sec_setup_plane);
    CodexDebugStepStatusLine("second_placeholder_add_setup_plane_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_section, NULL, e_std_sec_setup_plane);
    CodexDebugStepStatusLine("second_placeholder_add_setup_plane_add", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = CodexElemtreeValueElementAdd(e_std_sec_setup_plane, PRO_E_STD_SEC_PLANE, PRO_VALUE_TYPE_SELECTION, (ProAppData)place_plane_sel);
    CodexDebugStepStatusLine("second_placeholder_set_sec_plane_direct", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR)
    {
        int view_dir = PRO_SEC_VIEW_DIR_SIDE_ONE;
        status = CodexElemtreeValueElementAdd(e_std_sec_setup_plane, PRO_E_STD_SEC_PLANE_VIEW_DIR, PRO_VALUE_TYPE_INT, (ProAppData)&view_dir);
    }
    CodexDebugStepStatusLine("second_placeholder_set_view_dir_direct", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexElemtreeValueElementAdd(e_std_sec_setup_plane, PRO_E_STD_SEC_PLANE_ORIENT_DIR, PRO_VALUE_TYPE_INT, (ProAppData)&orient_dir);
    }
    CodexDebugStepStatusLine("second_placeholder_set_orient_dir_direct", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = CodexElemtreeValueElementAdd(e_std_sec_setup_plane, PRO_E_STD_SEC_PLANE_ORIENT_REF, PRO_VALUE_TYPE_SELECTION, (ProAppData)orient_plane_sel);
    CodexDebugStepStatusLine("second_placeholder_set_orient_ref_direct", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_EXT_DEPTH, &e_std_ext_depth);
    CodexDebugStepStatusLine("second_placeholder_add_depth_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_ext_depth);
    CodexDebugStepStatusLine("second_placeholder_add_depth_add", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM, &e_ext_depth_from);
    CodexDebugStepStatusLine("second_placeholder_add_depth_from_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_ext_depth, NULL, e_ext_depth_from);
    CodexDebugStepStatusLine("second_placeholder_add_depth_from_add", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM_TYPE, &e_ext_depth_from_type);
    CodexDebugStepStatusLine("second_placeholder_set_depth_from_type_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_ext_depth_from_type, PRO_EXT_DEPTH_FROM_BLIND);
    CodexDebugStepStatusLine("second_placeholder_set_depth_from_type_value", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_from, NULL, e_ext_depth_from_type);
    CodexDebugStepStatusLine("second_placeholder_set_depth_from_type_add", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM_VALUE, &e_ext_depth_from_value);
    CodexDebugStepStatusLine("second_placeholder_set_depth_from_value_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElementDoubleSet(e_ext_depth_from_value, depth_value);
    CodexDebugStepStatusLine("second_placeholder_set_depth_from_value_value", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_from, NULL, e_ext_depth_from_value);
    CodexDebugStepStatusLine("second_placeholder_set_depth_from_value_add", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_TO, &e_ext_depth_to);
    CodexDebugStepStatusLine("second_placeholder_add_depth_to_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_ext_depth, NULL, e_ext_depth_to);
    CodexDebugStepStatusLine("second_placeholder_add_depth_to_add", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_TO_TYPE, &e_ext_depth_to_type);
    CodexDebugStepStatusLine("second_placeholder_set_depth_to_type_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_ext_depth_to_type, PRO_EXT_DEPTH_TO_BLIND);
    CodexDebugStepStatusLine("second_placeholder_set_depth_to_type_value", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_to, NULL, e_ext_depth_to_type);
    CodexDebugStepStatusLine("second_placeholder_set_depth_to_type_add", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_TO_VALUE, &e_ext_depth_to_value);
    CodexDebugStepStatusLine("second_placeholder_set_depth_to_value_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElementDoubleSet(e_ext_depth_to_value, 0.0);
    CodexDebugStepStatusLine("second_placeholder_set_depth_to_value_value", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_to, NULL, e_ext_depth_to_value);
    CodexDebugStepStatusLine("second_placeholder_set_depth_to_value_add", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProMdlCurrentGet(&current_model);
    CodexDebugStepStatusLine("second_placeholder_prepare_current_model", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProMdlToModelitem(current_model, &model_item);
    CodexDebugStepStatusLine("second_placeholder_prepare_model_item", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    CodexDebugStepStatusLine("second_placeholder_prepare_model_sel", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    CodexDebugStepStatusLine("second_placeholder_prepare_opts_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR)
    {
        opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
        status = PRO_TK_NO_ERROR;
    }
    CodexDebugStepStatusLine("second_placeholder_prepare_opts_value", status, last_step, sizeof(last_step));

    snprintf(
        context_line,
        sizeof(context_line),
        "second_placeholder_context_fresh_objects=%d",
        (root != NULL && model_sel != NULL && opts != NULL) ? 1 : 0);
    CodexAppendDebugFile(context_line);

    if (status == PRO_TK_NO_ERROR) status = ProSelectionModelitemGet(model_sel, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProModelitemMdlGet(&model_item, &owner);
    if (status == PRO_TK_NO_ERROR && ProModelitemNameGet(&model_item, solid_name) == PRO_TK_NO_ERROR)
    {
        ProWstringToString(solid_name_a, solid_name);
    }
    snprintf(
        context_line,
        sizeof(context_line),
        "second_placeholder_context_model_sel=status:%d(%s);id:%d;type:%d;name:%s;owner_match:%d",
        status,
        CodexErrorLabel(status),
        model_item.id,
        model_item.type,
        solid_name_a[0] != '\0' ? solid_name_a : "(unnamed)",
        owner == (ProMdl)solid ? 1 : 0);
    CodexAppendDebugFile(context_line);
    if (status != PRO_TK_NO_ERROR || owner != (ProMdl)solid)
    {
        status = PRO_TK_BAD_INPUTS;
        CodexAppendDebugFile("second_placeholder_context_short_circuit=model_sel_owner_mismatch");
        goto cleanup;
    }

    CodexLogSelectionContext("second_placeholder_context_place_plane", place_plane_sel, solid);
    CodexLogSelectionContext("second_placeholder_context_orient_plane", orient_plane_sel, solid);

    status = ProSelectionModelitemGet(place_plane_sel, &place_item);
    if (status == PRO_TK_NO_ERROR) status = ProModelitemMdlGet(&place_item, &owner);
    if (status != PRO_TK_NO_ERROR || owner != (ProMdl)solid)
    {
        CodexAppendDebugFile("second_placeholder_context_short_circuit=place_plane_owner_mismatch");
        if (status == PRO_TK_NO_ERROR) status = PRO_TK_BAD_INPUTS;
        goto cleanup;
    }

    status = ProSelectionModelitemGet(orient_plane_sel, &orient_item);
    if (status == PRO_TK_NO_ERROR) status = ProModelitemMdlGet(&orient_item, &owner);
    if (status != PRO_TK_NO_ERROR || owner != (ProMdl)solid)
    {
        CodexAppendDebugFile("second_placeholder_context_short_circuit=orient_plane_owner_mismatch");
        if (status == PRO_TK_NO_ERROR) status = PRO_TK_BAD_INPUTS;
        goto cleanup;
    }

    status = ProSolidFeatVisit(solid, CodexVisitFeaturePresence, NULL, &feature_context);
    snprintf(
        context_line,
        sizeof(context_line),
        "second_placeholder_context_non_csys_features=status:%d(%s);public:%d;non_csys:%d;has_non_csys:%d",
        status,
        CodexErrorLabel(status),
        feature_context.public_feature_count,
        feature_context.non_csys_public_feature_count,
        feature_context.non_csys_public_feature_count > 0 ? 1 : 0);
    CodexAppendDebugFile(context_line);
    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_NOT_FOUND)
    {
        goto cleanup;
    }
    if (feature_context.non_csys_public_feature_count <= 0)
    {
        status = PRO_TK_BAD_INPUTS;
        CodexAppendDebugFile("second_placeholder_context_short_circuit=no_non_csys_host_feature");
        goto cleanup;
    }

    CodexAppendDebugFile("second_placeholder_prepare_create_args=ready");
    memset(&feature, 0, sizeof(feature));
    memset(&errors, 0, sizeof(errors));
    CodexAppendDebugFile("second_placeholder_prepare_create_state=feature_zeroed;errors_zeroed");
    CodexAppendDebugFile("second_placeholder_enter_create_call=1");
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    CodexDebugStepStatusLine("second_placeholder_create_attempt", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProFeatureElemtreeExtract(&feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree);
    CodexDebugStepStatusLine("second_placeholder_extract_tree", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    path_items_nested[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
    path_items_nested[0].path_item.elem_id = PRO_E_STD_SECTION;
    path_items_nested[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
    path_items_nested[1].path_item.elem_id = PRO_E_SKETCHER;

    status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR) status = ProElempathDataSet(sketch_path, path_items_nested, 2);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&cur_sec);
    CodexDebugStepStatusLine("second_placeholder_get_cur_sec", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexPopulateRectangleSectionEntities(cur_sec, rect_length, rect_width);
    CodexDebugStepStatusLine("second_placeholder_build_rect", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("second_placeholder_rollback_point=before_section_finalize");
        goto cleanup;
    }

    status = CodexFinalizeSectionWithTrace("second_placeholder", cur_sec, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("second_placeholder_rollback_point=before_redefine");
        goto cleanup;
    }

    CodexAppendDebugFile("second_placeholder_closed_section_ready=1");

    status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
    CodexDebugStepStatusLine("second_placeholder_prepare_redefine_path", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
    CodexDebugStepStatusLine("second_placeholder_prepare_redefine_opts", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR)
    {
        redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
        status = ProFeatureWithoptionsRedefine(&comp_path, &feature, created_elemtree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    }
    CodexDebugStepStatusLine("second_placeholder_redefine", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("second_placeholder_rollback_point=before_redefine_commit");
    }
    else
    {
        CodexAppendDebugFile("second_placeholder_second_feature_ready=1");
    }

cleanup:
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", last_step[0] != '\0' ? last_step : "; no debug generated");
    }

    if (redefine_opts != NULL) ProArrayFree((ProArray *)&redefine_opts);
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    if (sketch_path != NULL) ProElempathFree(&sketch_path);
    if (created_elemtree != NULL) ProFeatureElemtreeFree(&feature, created_elemtree);
    if (root != NULL) ProElementFree(&root);
    if (model_sel != NULL) ProSelectionFree(&model_sel);

    return status;
}

static ProError CodexCreateBracketSecondFeatureStagedSketch(
    ProSolid solid,
    double length,
    double width,
    double height,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProSelection place_plane_tree_sel = NULL;
    ProSelection orient_plane_tree_sel = NULL;
    ProSelection proj_place_plane_sel = NULL;
    ProSelection proj_orient_plane_sel = NULL;
    ProSelection datum_proj_refs[2] = {NULL, NULL};
    ProSelection *sketch_refs = NULL;
    ProSelection proj_edge_refs[2] = {NULL, NULL};
    ProSurface place_plane_surface = NULL;
    ProSurface orient_plane_surface = NULL;
    ProSurface proj_place_plane_surface = NULL;
    ProMdl current_model = NULL;
    ProReference sketch_plane_ref = NULL;
    ProReference orient_plane_ref = NULL;
    ProModelitem model_item;
    ProFeature feature;
    ProFeatureCreateOptions *opts = NULL;
    ProFeatureCreateOptions *redefine_opts = NULL;
    ProElement root = NULL;
    ProElement feature_type = NULL;
    ProElement curve_type = NULL;
    ProElement std_section = NULL;
    ProElement setup_plane = NULL;
    ProElement sec_plane = NULL;
    ProElement view_dir_elem = NULL;
    ProElement orient_dir_elem = NULL;
    ProElement orient_ref = NULL;
    ProElement created_elemtree = NULL;
    ProElement sketch_element = NULL;
    ProSection cur_sec = NULL;
    ProAsmcomppath comp_path;
    ProElempath sketch_path = NULL;
    ProElempathItem path_items_nested[2];
    char last_step[192] = "";
    char mode_line[160];
    double rect_length = 20.0;
    double rect_width = 12.0;
    double depth_value = 8.0;
    int projected_ref_ids[2] = {-1, -1};
    int orient_dir = PRO_SEC_ORIENT_DIR_UP;
    int view_dir = PRO_SEC_VIEW_DIR_SIDE_ONE;
    ProErrorlist ext_errors;
    char ext_debug[256] = "";

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&comp_path, 0, sizeof(comp_path));
    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }
    memset(&ext_errors, 0, sizeof(ext_errors));

    CodexComputeBracketSecondaryProfile(length, width, height, &rect_length, &rect_width, &depth_value);

    snprintf(mode_line, sizeof(mode_line), "mode=official_second_feature_staged_sketch");
    CodexAppendDebugFile(mode_line);
    snprintf(mode_line, sizeof(mode_line), "feature_branch=second_staged_sketch; rect=%.3fx%.3f", rect_length, rect_width);
    CodexAppendDebugFile(mode_line);

    status = CodexFindDefaultDatumPlaneSelections(solid, &place_plane_sel, &orient_plane_sel);
    CodexDebugStepStatusLine("second_staged_find_default_planes", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindModelPlaneSurfaceSelections(solid, &place_plane_sel, &orient_plane_sel);
    }
    CodexDebugStepStatusLine("second_staged_find_planes", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    orient_dir = CodexPlaceholderOrientDirChoose(place_plane_sel, orient_plane_sel);

    status = CodexSelectionToSurface(place_plane_sel, solid, &place_plane_surface);
    CodexDebugStepStatusLine("second_staged_get_sec_plane_surface", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexSelectionToSurface(orient_plane_sel, solid, &orient_plane_surface);
    CodexDebugStepStatusLine("second_staged_get_orient_plane_surface", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexFindProjectionSurfaceAndEdges(solid, &proj_place_plane_sel, &proj_edge_refs[0], &proj_edge_refs[1]);
    CodexDebugStepStatusLine("second_staged_find_projection_refs", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindProjectionEdgesAcrossSolid(solid, &proj_edge_refs[0], &proj_edge_refs[1]);
        CodexDebugStepStatusLine("second_staged_find_projection_refs_global", status, last_step, sizeof(last_step));
    }
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindNamedSurfaceSelection(solid, L"TOP", &datum_proj_refs[0]);
        CodexDebugStepStatusLine("second_staged_find_datum_proj_ref0", status, last_step, sizeof(last_step));
        if (status == PRO_TK_NO_ERROR)
        {
            status = CodexFindNamedSurfaceSelection(solid, L"RIGHT", &datum_proj_refs[1]);
            CodexDebugStepStatusLine("second_staged_find_datum_proj_ref1", status, last_step, sizeof(last_step));
        }
        if (status == PRO_TK_NO_ERROR)
        {
            proj_edge_refs[0] = datum_proj_refs[0];
            proj_edge_refs[1] = datum_proj_refs[1];
            datum_proj_refs[0] = NULL;
            datum_proj_refs[1] = NULL;
            CodexAppendDebugFile("second_staged_projection_ref_mode=datum_intersections");
        }
    }
    if (status == PRO_TK_NO_ERROR && proj_place_plane_sel != NULL)
    {
        status = CodexSelectionToSurface(proj_place_plane_sel, solid, &proj_place_plane_surface);
        CodexDebugStepStatusLine("second_staged_get_projection_surface", status, last_step, sizeof(last_step));
    }
    if (status == PRO_TK_NO_ERROR && proj_place_plane_sel == NULL)
    {
        CodexAppendDebugFile("second_staged_projection_surface_mode=global_edge_pool");
    }
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexCopySurfaceSelectionOfficial(solid, place_plane_surface, &place_plane_tree_sel);
    CodexDebugStepStatusLine("second_staged_copy_sec_plane_sel_official", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexCopySurfaceSelectionOfficial(solid, orient_plane_surface, &orient_plane_tree_sel);
    CodexDebugStepStatusLine("second_staged_copy_orient_plane_sel_official", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    sketch_refs = (ProSelection *)calloc(2, sizeof(ProSelection));
    if (sketch_refs == NULL)
    {
        status = PRO_TK_OUT_OF_MEMORY;
        CodexDebugStepStatusLine("second_staged_alloc_sketch_refs", status, last_step, sizeof(last_step));
        goto cleanup;
    }
    status = ProSelectionCopy(place_plane_tree_sel, &sketch_refs[0]);
    CodexDebugStepStatusLine("second_staged_copy_sketch_ref0", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProSelectionCopy(orient_plane_tree_sel, &sketch_refs[1]);
    CodexDebugStepStatusLine("second_staged_copy_sketch_ref1", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    CodexDebugStepStatusLine("second_staged_alloc_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CURVE, &feature_type);
    CodexDebugStepStatusLine("second_staged_set_feature_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(root, NULL, feature_type);
    CodexDebugStepStatusLine("second_staged_link_feature_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexElementInt(PRO_E_CURVE_TYPE, PRO_CURVE_TYPE_SKETCHED, &curve_type);
    CodexDebugStepStatusLine("second_staged_set_curve_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(root, NULL, curve_type);
    CodexDebugStepStatusLine("second_staged_link_curve_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProElementAlloc(PRO_E_STD_SECTION, &std_section);
    CodexDebugStepStatusLine("second_staged_add_std_section_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(root, NULL, std_section);
    CodexDebugStepStatusLine("second_staged_link_std_section_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &setup_plane);
    CodexDebugStepStatusLine("second_staged_add_setup_plane_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(std_section, NULL, setup_plane);
    CodexDebugStepStatusLine("second_staged_link_setup_plane_shell", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProSelectionToReference(place_plane_tree_sel, &sketch_plane_ref);
    CodexDebugStepStatusLine("second_staged_sec_plane_to_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElementAlloc(PRO_E_STD_SEC_PLANE, &sec_plane);
    CodexDebugStepStatusLine("second_staged_set_sec_plane_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElementReferenceSet(sec_plane, sketch_plane_ref);
    CodexDebugStepStatusLine("second_staged_set_sec_plane_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(setup_plane, NULL, sec_plane);
    CodexDebugStepStatusLine("second_staged_set_sec_plane_direct", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, view_dir, &view_dir_elem);
    CodexDebugStepStatusLine("second_staged_set_view_dir_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(setup_plane, NULL, view_dir_elem);
    CodexDebugStepStatusLine("second_staged_set_view_dir_direct", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, orient_dir, &orient_dir_elem);
    CodexDebugStepStatusLine("second_staged_set_orient_dir_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(setup_plane, NULL, orient_dir_elem);
    CodexDebugStepStatusLine("second_staged_set_orient_dir_direct", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProSelectionToReference(orient_plane_tree_sel, &orient_plane_ref);
    CodexDebugStepStatusLine("second_staged_orient_ref_to_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElementAlloc(PRO_E_STD_SEC_PLANE_ORIENT_REF, &orient_ref);
    CodexDebugStepStatusLine("second_staged_set_orient_ref_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElementReferenceSet(orient_ref, orient_plane_ref);
    CodexDebugStepStatusLine("second_staged_set_orient_ref_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(setup_plane, NULL, orient_ref);
    CodexDebugStepStatusLine("second_staged_set_orient_ref_direct", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    CodexDebugStepStatusLine("second_staged_link_setup_plane", PRO_TK_NO_ERROR, last_step, sizeof(last_step));
    CodexAppendDebugFile("second_staged_skip_precreate_sketcher=1");
    CodexDebugStepStatusLine("second_staged_link_std_section_shell", PRO_TK_NO_ERROR, last_step, sizeof(last_step));
    CodexAppendDebugFile("second_staged_curve_tree_ready=0(NO_ERROR)");
    status = PRO_TK_NO_ERROR;
    CodexDebugStepStatusLine("second_staged_build_curve_tree", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProMdlCurrentGet(&current_model);
    CodexDebugStepStatusLine("second_staged_prepare_current_model", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProMdlToModelitem(current_model, &model_item);
    CodexDebugStepStatusLine("second_staged_prepare_model_item", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    CodexDebugStepStatusLine("second_staged_prepare_model_sel", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    CodexDebugStepStatusLine("second_staged_prepare_opts", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR)
    {
        opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
        status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    }
    CodexDebugStepStatusLine("second_staged_create_sketch_feature", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProFeatureElemtreeExtract(&feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree);
    CodexDebugStepStatusLine("second_staged_extract_tree", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR)
    {
        path_items_nested[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[0].path_item.elem_id = PRO_E_STD_SECTION;
        path_items_nested[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[1].path_item.elem_id = PRO_E_SKETCHER;
        status = ProElempathDataSet(sketch_path, path_items_nested, 2);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&cur_sec);
    CodexDebugStepStatusLine("second_staged_get_cur_sec", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    CodexDebugStepStatusLine("second_staged_collect_proj_edges", PRO_TK_NO_ERROR, last_step, sizeof(last_step));

    status = ProSectionEntityFromProjection(cur_sec, proj_edge_refs[0], &projected_ref_ids[0]);
    CodexDebugStepStatusLine("second_staged_project_ref0", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProSectionEntityFromProjection(cur_sec, proj_edge_refs[1], &projected_ref_ids[1]);
    CodexDebugStepStatusLine("second_staged_project_ref1", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexPopulateRectangleSectionEntities(cur_sec, rect_length, rect_width);
    CodexDebugStepStatusLine("second_staged_build_rect", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("second_staged_rollback_point=before_section_finalize");
        goto cleanup;
    }

    status = CodexFinalizeSectionWithTrace("second_staged", cur_sec, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("second_staged_rollback_point=before_redefine");
        goto cleanup;
    }

    CodexAppendDebugFile("second_staged_proof_checkpoint=section_ready");
    CodexAppendDebugFile("second_staged_next_checkpoint=redefine_sketch_feature");
    status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
    CodexDebugStepStatusLine("second_staged_prepare_redefine_path", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("second_staged_rollback_point=before_redefine");
        goto cleanup;
    }

    status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
    CodexDebugStepStatusLine("second_staged_prepare_redefine_opts", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("second_staged_rollback_point=before_redefine");
        goto cleanup;
    }

    redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
    status = ProFeatureWithoptionsRedefine(&comp_path, &feature, created_elemtree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    CodexDebugStepStatusLine("second_staged_redefine_sketch_feature", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("second_staged_rollback_point=before_redefine_commit");
        goto cleanup;
    }

    CodexAppendDebugFile("second_staged_sketch_geometry_persisted=1");
    CodexAppendDebugFile("second_staged_handoff_ready=1");
    CodexAppendDebugFile("second_staged_handoff_family=bracket");
    CodexAppendDebugFile("second_staged_handoff_next_capability=external_sketch_protrusion");
    status = CodexCreateExternalSketchProtrusion(
        solid,
        &feature,
        depth_value,
        1,
        0,
        &ext_errors,
        ext_debug,
        sizeof(ext_debug));
    if (status == PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("second_staged_external_sketch_protrusion=1");
    }
    else
    {
        CodexDebugStepStatusLine("second_staged_external_sketch_protrusion", status, last_step, sizeof(last_step));
        if (ext_debug[0] != '\0')
        {
            CodexAppendDebugFile(ext_debug);
        }
    }

cleanup:
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", last_step[0] != '\0' ? last_step : "; no debug generated");
    }

    if (redefine_opts != NULL) ProArrayFree((ProArray *)&redefine_opts);
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (place_plane_tree_sel != NULL) ProSelectionFree(&place_plane_tree_sel);
    if (orient_plane_tree_sel != NULL) ProSelectionFree(&orient_plane_tree_sel);
    if (proj_place_plane_sel != NULL) ProSelectionFree(&proj_place_plane_sel);
    if (proj_orient_plane_sel != NULL) ProSelectionFree(&proj_orient_plane_sel);
    if (datum_proj_refs[0] != NULL) ProSelectionFree(&datum_proj_refs[0]);
    if (datum_proj_refs[1] != NULL) ProSelectionFree(&datum_proj_refs[1]);
    if (proj_edge_refs[0] != NULL) ProSelectionFree(&proj_edge_refs[0]);
    if (proj_edge_refs[1] != NULL) ProSelectionFree(&proj_edge_refs[1]);
    if (sketch_refs != NULL)
    {
        if (sketch_refs[0] != NULL) ProSelectionFree(&sketch_refs[0]);
        if (sketch_refs[1] != NULL) ProSelectionFree(&sketch_refs[1]);
        free(sketch_refs);
    }
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    if (sketch_path != NULL) ProElempathFree(&sketch_path);
    if (created_elemtree != NULL) ProFeatureElemtreeFree(&feature, created_elemtree);
    if (root != NULL) ProElementFree(&root);
    if (model_sel != NULL) ProSelectionFree(&model_sel);

    return status;
}

static ProError CodexCreatePhoneCameraIslandFeature(
    ProSolid solid,
    double phone_length,
    double phone_width,
    double camera_length,
    double camera_width,
    double camera_height,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProSelection place_plane_tree_sel = NULL;
    ProSelection orient_plane_tree_sel = NULL;
    ProSelection proj_place_plane_sel = NULL;
    ProSelection datum_proj_refs[2] = {NULL, NULL};
    ProSelection proj_edge_refs[2] = {NULL, NULL};
    ProSurface place_plane_surface = NULL;
    ProSurface orient_plane_surface = NULL;
    ProSurface proj_place_plane_surface = NULL;
    ProMdl current_model = NULL;
    ProReference sketch_plane_ref = NULL;
    ProReference orient_plane_ref = NULL;
    ProModelitem model_item;
    ProFeature feature;
    ProFeatureCreateOptions *opts = NULL;
    ProFeatureCreateOptions *redefine_opts = NULL;
    ProElement root = NULL;
    ProElement feature_type = NULL;
    ProElement curve_type = NULL;
    ProElement std_section = NULL;
    ProElement setup_plane = NULL;
    ProElement sec_plane = NULL;
    ProElement view_dir_elem = NULL;
    ProElement orient_dir_elem = NULL;
    ProElement orient_ref = NULL;
    ProElement created_elemtree = NULL;
    ProElement sketch_element = NULL;
    ProSection cur_sec = NULL;
    ProAsmcomppath comp_path;
    ProElempath sketch_path = NULL;
    ProElempathItem path_items_nested[2];
    char last_step[192] = "";
    char mode_line[192];
    double rect_length = 24.0;
    double rect_width = 18.0;
    double depth_value = 2.0;
    double rect_origin_x = 0.0;
    double rect_origin_y = 0.0;
    int projected_ref_ids[2] = {-1, -1};
    int orient_dir = PRO_SEC_ORIENT_DIR_UP;
    int view_dir = PRO_SEC_VIEW_DIR_SIDE_ONE;
    ProErrorlist ext_errors;
    char ext_debug[256] = "";

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&comp_path, 0, sizeof(comp_path));
    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }
    memset(&ext_errors, 0, sizeof(ext_errors));

    CodexComputePhoneCameraIslandProfile(
        phone_length,
        phone_width,
        camera_length,
        camera_width,
        camera_height,
        &rect_origin_x,
        &rect_origin_y,
        &rect_length,
        &rect_width,
        &depth_value);

    snprintf(mode_line, sizeof(mode_line), "mode=phone_camera_island_staged_sketch");
    CodexAppendDebugFile(mode_line);
    snprintf(
        mode_line,
        sizeof(mode_line),
        "feature_branch=phone_camera_island; rect=%.3fx%.3f; origin=%.3f,%.3f; depth=%.3f",
        rect_length,
        rect_width,
        rect_origin_x,
        rect_origin_y,
        depth_value);
    CodexAppendDebugFile(mode_line);

    status = CodexFindDefaultDatumPlaneSelections(solid, &place_plane_sel, &orient_plane_sel);
    CodexDebugStepStatusLine("phone_camera_find_default_planes", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindModelPlaneSurfaceSelections(solid, &place_plane_sel, &orient_plane_sel);
    }
    CodexDebugStepStatusLine("phone_camera_find_planes", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    orient_dir = CodexPlaceholderOrientDirChoose(place_plane_sel, orient_plane_sel);

    status = CodexFindLargestPlanarSurfaceAndEdges(solid, &proj_place_plane_sel, &proj_edge_refs[0], &proj_edge_refs[1]);
    CodexDebugStepStatusLine("phone_camera_find_largest_body_plane", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindProjectionSurfaceAndEdges(solid, &proj_place_plane_sel, &proj_edge_refs[0], &proj_edge_refs[1]);
    }
    CodexDebugStepStatusLine("phone_camera_find_projection_refs", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindProjectionEdgesAcrossSolid(solid, &proj_edge_refs[0], &proj_edge_refs[1]);
        CodexDebugStepStatusLine("phone_camera_find_projection_refs_global", status, last_step, sizeof(last_step));
    }
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindNamedSurfaceSelection(solid, L"TOP", &datum_proj_refs[0]);
        CodexDebugStepStatusLine("phone_camera_find_datum_proj_ref0", status, last_step, sizeof(last_step));
        if (status == PRO_TK_NO_ERROR)
        {
            status = CodexFindNamedSurfaceSelection(solid, L"RIGHT", &datum_proj_refs[1]);
            CodexDebugStepStatusLine("phone_camera_find_datum_proj_ref1", status, last_step, sizeof(last_step));
        }
        if (status == PRO_TK_NO_ERROR)
        {
            proj_edge_refs[0] = datum_proj_refs[0];
            proj_edge_refs[1] = datum_proj_refs[1];
            datum_proj_refs[0] = NULL;
            datum_proj_refs[1] = NULL;
            CodexAppendDebugFile("phone_camera_projection_ref_mode=datum_intersections");
        }
    }
    if (status == PRO_TK_NO_ERROR && proj_place_plane_sel != NULL)
    {
        status = CodexSelectionToSurface(proj_place_plane_sel, solid, &proj_place_plane_surface);
        CodexDebugStepStatusLine("phone_camera_get_projection_surface", status, last_step, sizeof(last_step));
    }
    if (status == PRO_TK_NO_ERROR && proj_place_plane_sel == NULL)
    {
        CodexAppendDebugFile("phone_camera_projection_surface_mode=global_edge_pool");
    }
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    if (proj_place_plane_sel != NULL)
    {
        if (place_plane_sel != NULL)
        {
            ProSelectionFree(&place_plane_sel);
        }
        status = ProSelectionCopy(proj_place_plane_sel, &place_plane_sel);
        CodexDebugStepStatusLine("phone_camera_use_projection_surface_as_place_plane", status, last_step, sizeof(last_step));
        if (status != PRO_TK_NO_ERROR)
        {
            goto cleanup;
        }
        CodexAppendDebugFile("phone_camera_place_plane_mode=body_surface");
    }

    status = CodexSelectionToSurface(place_plane_sel, solid, &place_plane_surface);
    CodexDebugStepStatusLine("phone_camera_get_sec_plane_surface", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexSelectionToSurface(orient_plane_sel, solid, &orient_plane_surface);
    CodexDebugStepStatusLine("phone_camera_get_orient_plane_surface", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexCopySurfaceSelectionOfficial(solid, place_plane_surface, &place_plane_tree_sel);
    CodexDebugStepStatusLine("phone_camera_copy_sec_plane_sel_official", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexCopySurfaceSelectionOfficial(solid, orient_plane_surface, &orient_plane_tree_sel);
    CodexDebugStepStatusLine("phone_camera_copy_orient_plane_sel_official", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    CodexDebugStepStatusLine("phone_camera_alloc_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CURVE, &feature_type);
    CodexDebugStepStatusLine("phone_camera_set_feature_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(root, NULL, feature_type);
    CodexDebugStepStatusLine("phone_camera_link_feature_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexElementInt(PRO_E_CURVE_TYPE, PRO_CURVE_TYPE_SKETCHED, &curve_type);
    CodexDebugStepStatusLine("phone_camera_set_curve_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(root, NULL, curve_type);
    CodexDebugStepStatusLine("phone_camera_link_curve_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProElementAlloc(PRO_E_STD_SECTION, &std_section);
    CodexDebugStepStatusLine("phone_camera_add_std_section_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(root, NULL, std_section);
    CodexDebugStepStatusLine("phone_camera_link_std_section_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &setup_plane);
    CodexDebugStepStatusLine("phone_camera_add_setup_plane_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(std_section, NULL, setup_plane);
    CodexDebugStepStatusLine("phone_camera_link_setup_plane_shell", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProSelectionToReference(place_plane_tree_sel, &sketch_plane_ref);
    CodexDebugStepStatusLine("phone_camera_sec_plane_to_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElementAlloc(PRO_E_STD_SEC_PLANE, &sec_plane);
    CodexDebugStepStatusLine("phone_camera_set_sec_plane_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElementReferenceSet(sec_plane, sketch_plane_ref);
    CodexDebugStepStatusLine("phone_camera_set_sec_plane_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(setup_plane, NULL, sec_plane);
    CodexDebugStepStatusLine("phone_camera_set_sec_plane_direct", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, view_dir, &view_dir_elem);
    CodexDebugStepStatusLine("phone_camera_set_view_dir_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(setup_plane, NULL, view_dir_elem);
    CodexDebugStepStatusLine("phone_camera_set_view_dir_direct", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, orient_dir, &orient_dir_elem);
    CodexDebugStepStatusLine("phone_camera_set_orient_dir_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(setup_plane, NULL, orient_dir_elem);
    CodexDebugStepStatusLine("phone_camera_set_orient_dir_direct", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProSelectionToReference(orient_plane_tree_sel, &orient_plane_ref);
    CodexDebugStepStatusLine("phone_camera_orient_ref_to_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElementAlloc(PRO_E_STD_SEC_PLANE_ORIENT_REF, &orient_ref);
    CodexDebugStepStatusLine("phone_camera_set_orient_ref_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElementReferenceSet(orient_ref, orient_plane_ref);
    CodexDebugStepStatusLine("phone_camera_set_orient_ref_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(setup_plane, NULL, orient_ref);
    CodexDebugStepStatusLine("phone_camera_set_orient_ref_direct", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProMdlCurrentGet(&current_model);
    CodexDebugStepStatusLine("phone_camera_prepare_current_model", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProMdlToModelitem(current_model, &model_item);
    CodexDebugStepStatusLine("phone_camera_prepare_model_item", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    CodexDebugStepStatusLine("phone_camera_prepare_model_sel", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    CodexDebugStepStatusLine("phone_camera_prepare_opts", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR)
    {
        opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
        status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    }
    CodexDebugStepStatusLine("phone_camera_create_sketch_feature", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProFeatureElemtreeExtract(&feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree);
    CodexDebugStepStatusLine("phone_camera_extract_tree", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR)
    {
        path_items_nested[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[0].path_item.elem_id = PRO_E_STD_SECTION;
        path_items_nested[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[1].path_item.elem_id = PRO_E_SKETCHER;
        status = ProElempathDataSet(sketch_path, path_items_nested, 2);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&cur_sec);
    CodexDebugStepStatusLine("phone_camera_get_cur_sec", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProSectionEntityFromProjection(cur_sec, proj_edge_refs[0], &projected_ref_ids[0]);
    CodexDebugStepStatusLine("phone_camera_project_ref0", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProSectionEntityFromProjection(cur_sec, proj_edge_refs[1], &projected_ref_ids[1]);
    CodexDebugStepStatusLine("phone_camera_project_ref1", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexPopulateRectangleSectionEntitiesAt(cur_sec, rect_origin_x, rect_origin_y, rect_length, rect_width);
    CodexDebugStepStatusLine("phone_camera_build_rect", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexFinalizeSectionWithTrace("phone_camera", cur_sec, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
    CodexDebugStepStatusLine("phone_camera_prepare_redefine_path", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
    CodexDebugStepStatusLine("phone_camera_prepare_redefine_opts", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
    status = ProFeatureWithoptionsRedefine(&comp_path, &feature, created_elemtree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    CodexDebugStepStatusLine("phone_camera_redefine_sketch_feature", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    CodexAppendDebugFile("phone_camera_sketch_geometry_persisted=1");
    status = CodexCreateExternalSketchProtrusion(
        solid,
        &feature,
        depth_value,
        1,
        0,
        &ext_errors,
        ext_debug,
        sizeof(ext_debug));
    if (status == PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("phone_camera_island_created=1");
    }
    else
    {
        CodexDebugStepStatusLine("phone_camera_external_sketch_protrusion", status, last_step, sizeof(last_step));
        if (ext_debug[0] != '\0')
        {
            CodexAppendDebugFile(ext_debug);
        }
    }

cleanup:
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", last_step[0] != '\0' ? last_step : "; no debug generated");
    }

    if (redefine_opts != NULL) ProArrayFree((ProArray *)&redefine_opts);
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (place_plane_tree_sel != NULL) ProSelectionFree(&place_plane_tree_sel);
    if (orient_plane_tree_sel != NULL) ProSelectionFree(&orient_plane_tree_sel);
    if (proj_place_plane_sel != NULL) ProSelectionFree(&proj_place_plane_sel);
    if (datum_proj_refs[0] != NULL) ProSelectionFree(&datum_proj_refs[0]);
    if (datum_proj_refs[1] != NULL) ProSelectionFree(&datum_proj_refs[1]);
    if (proj_edge_refs[0] != NULL) ProSelectionFree(&proj_edge_refs[0]);
    if (proj_edge_refs[1] != NULL) ProSelectionFree(&proj_edge_refs[1]);
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    if (sketch_path != NULL) ProElempathFree(&sketch_path);
    if (created_elemtree != NULL) ProFeatureElemtreeFree(&feature, created_elemtree);
    if (root != NULL) ProElementFree(&root);
    if (model_sel != NULL) ProSelectionFree(&model_sel);

    return status;
}

static ProError CodexCreateBracketRibFeature(
    ProSolid solid,
    double length,
    double width,
    double height,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    return CodexCreateSketchExtrudeFeature(
        solid,
        length,
        width,
        height,
        1,
        0,
        0,
        PRO_FEAT_PROTRUSION,
        CodexBuildRibSection,
        NULL,
        NULL,
        "bracket_rib_external",
        "build_rib_section",
        out_errors,
        debug_log,
        debug_log_size);

    ProError status;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProModelitem model_item;
    ProFeature feature;
    ProFeatureCreateOptions *opts = NULL;
    ProFeatureCreateOptions *redefine_opts = NULL;
    ProElement root = NULL;
    ProElement e_feature_type = NULL;
    ProElement e_feature_form = NULL;
    ProElement e_ext_surf_cut_solid_type = NULL;
    ProElement e_remove_material = NULL;
    ProElement e_std_ext_depth = NULL;
    ProElement e_ext_depth_from = NULL;
    ProElement e_ext_depth_from_type = NULL;
    ProElement e_ext_depth_from_value = NULL;
    ProElement e_ext_depth_to = NULL;
    ProElement e_ext_depth_to_type = NULL;
    ProElement e_ext_depth_to_value = NULL;
    ProElement e_std_section = NULL;
    ProElement e_std_sec_setup_plane = NULL;
    ProElement e_std_sec_plane = NULL;
    ProElement e_std_sec_plane_view_dir = NULL;
    ProElement e_std_sec_plane_orient_dir = NULL;
    ProElement e_std_sec_plane_orient_ref = NULL;
    ProElement created_elemtree = NULL;
    ProElement sketch_element = NULL;
    ProElempath sketch_path = NULL;
    ProElempathItem path_items_nested[2];
    ProSection cur_sec = NULL;
    ProSection precheck_section = NULL;
    ProSectionShape precheck_shape = PRO_SECSHAPE_EMPTY;
    ProIntlist precheck_entity_ids = NULL;
    int precheck_entity_count = 0;
    ProAsmcomppath comp_path;
    char stage_log[1024] = "";
    char mode_line[160];
    char precheck_fragment[160];
    double depth_value = 120.0;

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&comp_path, 0, sizeof(comp_path));
    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }

    if (height > 0.0)
    {
        depth_value = height;
    }

    snprintf(mode_line, sizeof(mode_line), "mode=official_sample_testextrude_bracket_rib");
    CodexAppendDebugFile(mode_line);
    snprintf(mode_line, sizeof(mode_line), "feature_branch=bracket_rib; primary=%.3f; secondary=%.3f; depth=%.3f", length, width, depth_value);
    CodexAppendDebugFile(mode_line);

    status = CodexFindModelPlaneSurfaceSelections(solid, &place_plane_sel, &orient_plane_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "precheck_rib_inputs", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexBuildRibSection(&precheck_section, length, width);
    if (status == PRO_TK_NO_ERROR) status = ProSectionShapeGet(precheck_section, &precheck_shape);
    if (status == PRO_TK_NO_ERROR) status = ProSectionEntityIdsGet(precheck_section, &precheck_entity_ids, &precheck_entity_count);
    if (status == PRO_TK_NO_ERROR && precheck_shape == PRO_SECSHAPE_EMPTY) status = PRO_TK_GENERAL_ERROR;
    if (status == PRO_TK_NO_ERROR && precheck_entity_count <= 0) status = PRO_TK_GENERAL_ERROR;
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "precheck_rib_section", status);
    if (status == PRO_TK_NO_ERROR)
    {
        snprintf(
            precheck_fragment,
            sizeof(precheck_fragment),
            "; rib_precheck_shape=%d; rib_precheck_entities=%d",
            (int)precheck_shape,
            precheck_entity_count);
        CodexAppendText(stage_log, sizeof(stage_log), precheck_fragment);
    }
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_alloc_root", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_FEATURE_TYPE, &e_feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_feature_type, PRO_FEAT_PROTRUSION);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_set_feature_type", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_FEATURE_FORM, &e_feature_form);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_feature_form, PRO_EXTRUDE);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_form);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_set_feature_form", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_EXT_SURF_CUT_SOLID_TYPE, PRO_EXT_FEAT_TYPE_SOLID, &e_ext_surf_cut_solid_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_ext_surf_cut_solid_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_set_solid_type", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_REMOVE_MATERIAL, PRO_EXT_MATERIAL_ADD, &e_remove_material);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_remove_material);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_set_material_side", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SECTION, &e_std_section);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_add_std_section", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &e_std_sec_setup_plane);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_section, NULL, e_std_sec_setup_plane);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_add_setup_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = CodexElementSelection(PRO_E_STD_SEC_PLANE, place_plane_sel, &e_std_sec_plane);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_set_sec_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, PRO_SEC_VIEW_DIR_SIDE_ONE, &e_std_sec_plane_view_dir);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_view_dir);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_set_view_dir", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, PRO_SEC_ORIENT_DIR_UP, &e_std_sec_plane_orient_dir);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_orient_dir);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_set_orient_dir", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = CodexElementSelection(PRO_E_STD_SEC_PLANE_ORIENT_REF, orient_plane_sel, &e_std_sec_plane_orient_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_orient_ref);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_set_orient_ref", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_EXT_DEPTH, &e_std_ext_depth);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_ext_depth);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM, &e_ext_depth_from);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_ext_depth, NULL, e_ext_depth_from);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM_TYPE, &e_ext_depth_from_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_ext_depth_from_type, PRO_EXT_DEPTH_FROM_BLIND);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_from, NULL, e_ext_depth_from_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM_VALUE, &e_ext_depth_from_value);
    if (status == PRO_TK_NO_ERROR) status = ProElementDoubleSet(e_ext_depth_from_value, depth_value);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_from, NULL, e_ext_depth_from_value);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_TO, &e_ext_depth_to);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_ext_depth, NULL, e_ext_depth_to);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_TO_TYPE, &e_ext_depth_to_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_ext_depth_to_type, PRO_EXT_DEPTH_TO_BLIND);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_to, NULL, e_ext_depth_to_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_TO_VALUE, &e_ext_depth_to_value);
    if (status == PRO_TK_NO_ERROR) status = ProElementDoubleSet(e_ext_depth_to_value, 0.0);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_to, NULL, e_ext_depth_to_value);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_add_depth", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_prepare_create", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_create_attempt", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureElemtreeExtract(&feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_extract_tree", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    path_items_nested[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
    path_items_nested[0].path_item.elem_id = PRO_E_STD_SECTION;
    path_items_nested[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
    path_items_nested[1].path_item.elem_id = PRO_E_SKETCHER;

    status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR) status = ProElempathDataSet(sketch_path, path_items_nested, 2);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&cur_sec);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_get_cur_sec", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexPopulateRibSectionEntities(cur_sec, length, width);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_copy_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFinalizeRibSection(cur_sec);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_regenerate_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_bind_sketcher", PRO_TK_NO_ERROR);
    CodexCheckpointDebug(stage_log);

    status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
        status = ProFeatureWithoptionsRedefine(&comp_path, &feature, created_elemtree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_redefine", status);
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
    if (precheck_entity_ids != NULL) ProArrayFree((ProArray *)&precheck_entity_ids);
    if (precheck_section != NULL) ProSectionFree(&precheck_section);
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    if (sketch_path != NULL) ProElempathFree(&sketch_path);
    if (created_elemtree != NULL) ProFeatureElemtreeFree(&feature, created_elemtree);
    if (root != NULL) ProElementFree(&root);
    if (model_sel != NULL) ProSelectionFree(&model_sel);

    return status;
}

static const wchar_t *CodexModelTypeLabel(ProMdlType type)
{
    switch (type)
    {
    case PRO_MDL_PART:
        return L"PART";
    case PRO_MDL_ASSEMBLY:
        return L"ASSEMBLY";
    case PRO_MDL_DRAWING:
        return L"DRAWING";
    case PRO_MDL_MFG:
        return L"MFG";
    case PRO_MDL_LAYOUT:
        return L"LAYOUT";
    case PRO_MDL_2DSECTION:
        return L"SECTION2D";
    case PRO_MDL_3DSECTION:
        return L"SECTION3D";
    default:
        return L"OTHER";
    }
}

