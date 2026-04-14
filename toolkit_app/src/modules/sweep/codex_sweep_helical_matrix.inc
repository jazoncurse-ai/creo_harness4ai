static ProError CodexWriteHelicalXmlTemplate(
    ProSolid solid,
    ProSelection place_plane_sel,
    ProSelection orient_ref_sel,
    ProSelection axis_sel,
    double pitch,
    ProPath xml_path_out,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status = PRO_TK_NO_ERROR;
    ProModelitem place_item;
    ProModelitem orient_item;
    ProModelitem axis_item;
    ProName model_name_w;
    char model_name[PRO_NAME_SIZE] = "";
    const char *xml_path_utf8 = "D:\\PTC\\CodexToolkitBridge\\queue\\helical_runtime.xml";
    FILE *xml_file = NULL;

    if (solid == NULL || place_plane_sel == NULL || orient_ref_sel == NULL || axis_sel == NULL || xml_path_out == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    memset(&place_item, 0, sizeof(place_item));
    memset(&orient_item, 0, sizeof(orient_item));
    memset(&axis_item, 0, sizeof(axis_item));
    memset(model_name_w, 0, sizeof(model_name_w));

    status = ProSelectionModelitemGet(place_plane_sel, &place_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionModelitemGet(orient_ref_sel, &orient_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionModelitemGet(axis_sel, &axis_item);
    if (status == PRO_TK_NO_ERROR) status = ProMdlNameGet((ProMdl)solid, model_name_w);
    if (status != PRO_TK_NO_ERROR) return status;

    ProWstringToString(model_name, model_name_w);

    xml_file = fopen(xml_path_utf8, "wb");
    if (xml_file == NULL) return PRO_TK_CANT_OPEN;

    fprintf(xml_file,
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n\n"
        "<PRO_E_FEATURE_TREE  AppName=\"Pro/ENGINEER\" AppVersion=\"10.0\"\n"
        "\t xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\"\n"
        "\t xsi:noNamespaceSchemaLocation=\"ProTKFeature.xsd\" type=\"compound\">\n"
        "  <PRO_E_FEATURE_TYPE type=\"int\">PRO_FEAT_CUT</PRO_E_FEATURE_TYPE>\n"
        "  <PRO_E_FEATURE_FORM type=\"int\">PRO_SWEEP</PRO_E_FEATURE_FORM>\n"
        "  <PRO_E_SWEEP_TYPE type=\"int\">0</PRO_E_SWEEP_TYPE>\n"
        "  <PRO_E_STD_FEATURE_NAME type=\"wstring\"></PRO_E_STD_FEATURE_NAME>\n"
        "  <PRO_E_HLSWP_SWP_SECTION type=\"compound\">\n"
        "    <PRO_E_STD_SEC_METHOD type=\"int\">0</PRO_E_STD_SEC_METHOD>\n"
        "    <PRO_E_SEC_USE_SKETCH type=\"selection\"></PRO_E_SEC_USE_SKETCH>\n"
        "    <PRO_E_STD_SEC_SELECT type=\"compound\">\n"
        "      <PRO_E_STD_CURVE_COLLECTION_APPL type=\"collection\"><PRO_XML_COLLECTION type=\"curve\"></PRO_XML_COLLECTION></PRO_E_STD_CURVE_COLLECTION_APPL>\n"
        "      <PRO_E_SURF_CHAIN_CMPND type=\"compound\">\n"
        "        <PRO_E_SURF_CHAIN_METHOD type=\"int\">0</PRO_E_SURF_CHAIN_METHOD>\n"
        "        <PRO_E_SURF_CHAIN_REF_SURFS type=\"array\">\n"
        "          <PRO_E_SURF_CHAIN_SURF type=\"compound\"><PRO_E_SURF_CHAIN_REF type=\"selection\"></PRO_E_SURF_CHAIN_REF></PRO_E_SURF_CHAIN_SURF>\n"
        "        </PRO_E_SURF_CHAIN_REF_SURFS>\n"
        "      </PRO_E_SURF_CHAIN_CMPND>\n"
        "      <PRO_E_STD_SEC_BLN_VERTS type=\"selection\"></PRO_E_STD_SEC_BLN_VERTS>\n"
        "    </PRO_E_STD_SEC_SELECT>\n"
        "    <PRO_E_STD_SEC_SETUP_PLANE type=\"compound\">\n"
        "      <PRO_E_STD_SEC_PLANE type=\"selection\"><PRO_XML_REFERENCE type=\"reference\"><PRO_XML_REFERENCE_OWNER type=\"owner\">%s.prt</PRO_XML_REFERENCE_OWNER><PRO_XML_REFERENCE_ID type=\"id\">%d</PRO_XML_REFERENCE_ID><PRO_XML_REFERENCE_TYPE type=\"protype\">PRO_SURFACE</PRO_XML_REFERENCE_TYPE></PRO_XML_REFERENCE></PRO_E_STD_SEC_PLANE>\n"
        "      <PRO_E_STD_SEC_PLANE_VIEW_DIR type=\"int\">0</PRO_E_STD_SEC_PLANE_VIEW_DIR>\n"
        "      <PRO_E_STD_SEC_PLANE_ORIENT_DIR type=\"int\">0</PRO_E_STD_SEC_PLANE_ORIENT_DIR>\n"
        "      <PRO_E_STD_SEC_PLANE_ORIENT_REF type=\"selection\"><PRO_XML_REFERENCE type=\"reference\"><PRO_XML_REFERENCE_OWNER type=\"owner\">%s.prt</PRO_XML_REFERENCE_OWNER><PRO_XML_REFERENCE_ID type=\"id\">%d</PRO_XML_REFERENCE_ID><PRO_XML_REFERENCE_TYPE type=\"protype\">PRO_SURFACE</PRO_XML_REFERENCE_TYPE></PRO_XML_REFERENCE></PRO_E_STD_SEC_PLANE_ORIENT_REF>\n"
        "    </PRO_E_STD_SEC_SETUP_PLANE>\n"
        "    <PRO_E_SKETCHER type=\"pointer\">**</PRO_E_SKETCHER>\n"
        "  </PRO_E_HLSWP_SWP_SECTION>\n"
        "  <PRO_E_EXT_SURF_CUT_SOLID_TYPE type=\"int\">917</PRO_E_EXT_SURF_CUT_SOLID_TYPE>\n"
        "  <PRO_E_REMOVE_MATERIAL type=\"int\">916</PRO_E_REMOVE_MATERIAL>\n"
        "  <PRO_E_FEAT_FORM_IS_THIN type=\"int\">0</PRO_E_FEAT_FORM_IS_THIN>\n"
        "  <PRO_E_STD_MATRLSIDE type=\"int\">2</PRO_E_STD_MATRLSIDE>\n"
        "  <PRO_E_THICKNESS type=\"double\">0.000000</PRO_E_THICKNESS>\n"
        "  <PRO_E_STD_SECTION type=\"compound\">\n"
        "    <PRO_E_STD_SEC_METHOD type=\"int\">0</PRO_E_STD_SEC_METHOD>\n"
        "    <PRO_E_SEC_USE_SKETCH type=\"selection\"></PRO_E_SEC_USE_SKETCH>\n"
        "    <PRO_E_STD_SEC_SELECT type=\"compound\">\n"
        "      <PRO_E_STD_CURVE_COLLECTION_APPL type=\"collection\"><PRO_XML_COLLECTION type=\"curve\"></PRO_XML_COLLECTION></PRO_E_STD_CURVE_COLLECTION_APPL>\n"
        "      <PRO_E_SURF_CHAIN_CMPND type=\"compound\">\n"
        "        <PRO_E_SURF_CHAIN_METHOD type=\"int\">0</PRO_E_SURF_CHAIN_METHOD>\n"
        "        <PRO_E_SURF_CHAIN_REF_SURFS type=\"array\">\n"
        "          <PRO_E_SURF_CHAIN_SURF type=\"compound\"><PRO_E_SURF_CHAIN_REF type=\"selection\"></PRO_E_SURF_CHAIN_REF></PRO_E_SURF_CHAIN_SURF>\n"
        "        </PRO_E_SURF_CHAIN_REF_SURFS>\n"
        "      </PRO_E_SURF_CHAIN_CMPND>\n"
        "      <PRO_E_STD_SEC_BLN_VERTS type=\"selection\"></PRO_E_STD_SEC_BLN_VERTS>\n"
        "    </PRO_E_STD_SEC_SELECT>\n"
        "    <PRO_E_STD_SEC_SETUP_PLANE type=\"compound\">\n"
        "      <PRO_E_STD_SEC_PLANE type=\"selection\"><PRO_XML_REFERENCE type=\"reference\"><PRO_XML_REFERENCE_OWNER type=\"owner\">%s.prt</PRO_XML_REFERENCE_OWNER><PRO_XML_REFERENCE_ID type=\"id\">%d</PRO_XML_REFERENCE_ID><PRO_XML_REFERENCE_TYPE type=\"protype\">PRO_SURFACE</PRO_XML_REFERENCE_TYPE></PRO_XML_REFERENCE></PRO_E_STD_SEC_PLANE>\n"
        "      <PRO_E_STD_SEC_PLANE_VIEW_DIR type=\"int\">1</PRO_E_STD_SEC_PLANE_VIEW_DIR>\n"
        "      <PRO_E_STD_SEC_PLANE_ORIENT_DIR type=\"int\">0</PRO_E_STD_SEC_PLANE_ORIENT_DIR>\n"
        "      <PRO_E_STD_SEC_PLANE_ORIENT_REF type=\"selection\"><PRO_XML_REFERENCE type=\"reference\"><PRO_XML_REFERENCE_OWNER type=\"owner\">%s.prt</PRO_XML_REFERENCE_OWNER><PRO_XML_REFERENCE_ID type=\"id\">%d</PRO_XML_REFERENCE_ID><PRO_XML_REFERENCE_TYPE type=\"protype\">PRO_SURFACE</PRO_XML_REFERENCE_TYPE></PRO_XML_REFERENCE></PRO_E_STD_SEC_PLANE_ORIENT_REF>\n"
        "    </PRO_E_STD_SEC_SETUP_PLANE>\n"
        "    <PRO_E_SKETCHER type=\"pointer\">**</PRO_E_SKETCHER>\n"
        "  </PRO_E_STD_SECTION>\n"
        "  <PRO_E_HLSWP_SK_ORIENT_OPT type=\"int\">0</PRO_E_HLSWP_SK_ORIENT_OPT>\n"
        "  <PRO_E_HLSWP_SKET_FLIP_OPT type=\"int\">0</PRO_E_HLSWP_SKET_FLIP_OPT>\n"
        "  <PRO_E_REVOLVE_AXIS type=\"selection\"><PRO_XML_REFERENCE type=\"reference\"><PRO_XML_REFERENCE_OWNER type=\"owner\">%s.prt</PRO_XML_REFERENCE_OWNER><PRO_XML_REFERENCE_ID type=\"id\">%d</PRO_XML_REFERENCE_ID><PRO_XML_REFERENCE_TYPE type=\"protype\">PRO_AXIS</PRO_XML_REFERENCE_TYPE></PRO_XML_REFERENCE></PRO_E_REVOLVE_AXIS>\n"
        "  <PRO_E_REVOLVE_AXIS_OPT type=\"int\">-1</PRO_E_REVOLVE_AXIS_OPT>\n"
        "  <PRO_E_HLSWP_ARR type=\"array\">\n"
        "    <PRO_E_HLSWP_CMPS type=\"compound\">\n"
        "      <PRO_E_HLSWP_PITCH_REF type=\"selection\"></PRO_E_HLSWP_PITCH_REF>\n"
        "      <PRO_E_HLSWP_PITCH_VAL type=\"double\">%.6f</PRO_E_HLSWP_PITCH_VAL>\n"
        "      <PRO_E_HLSWP_PITCH_REF_OPT type=\"int\">0</PRO_E_HLSWP_PITCH_REF_OPT>\n"
        "      <PRO_E_HLSWP_DBL_PARAM type=\"double\">0.000000</PRO_E_HLSWP_DBL_PARAM>\n"
        "      <PRO_E_HLSWP_REF_VALUE type=\"double\">0.000000</PRO_E_HLSWP_REF_VALUE>\n"
        "    </PRO_E_HLSWP_CMPS>\n"
        "  </PRO_E_HLSWP_ARR>\n"
        "  <PRO_E_HLSWP_SEC_OPT type=\"int\">0</PRO_E_HLSWP_SEC_OPT>\n"
        "  <PRO_E_END_SRF_ATTR type=\"int\">0</PRO_E_END_SRF_ATTR>\n"
        "  <PRO_E_HLSWP_HAND_OPT type=\"int\">0</PRO_E_HLSWP_HAND_OPT>\n"
        "  <PRO_E_SWEEP_3D_SECTION_CMP type=\"compound\">\n"
        "    <PRO_E_SWEEP_3D_SEC_TYPE type=\"int\">0</PRO_E_SWEEP_3D_SEC_TYPE>\n"
        "    <PRO_E_SWEEP_3D_EXT_SEC type=\"compound\">\n"
        "      <PRO_E_STD_SEC_METHOD type=\"int\">0</PRO_E_STD_SEC_METHOD>\n"
        "      <PRO_E_SEC_USE_SKETCH type=\"selection\"></PRO_E_SEC_USE_SKETCH>\n"
        "      <PRO_E_STD_SEC_SELECT type=\"compound\"><PRO_E_STD_CURVE_COLLECTION_APPL type=\"collection\"><PRO_XML_COLLECTION type=\"curve\"></PRO_XML_COLLECTION></PRO_E_STD_CURVE_COLLECTION_APPL><PRO_E_SURF_CHAIN_CMPND type=\"compound\"><PRO_E_SURF_CHAIN_METHOD type=\"int\">0</PRO_E_SURF_CHAIN_METHOD><PRO_E_SURF_CHAIN_REF_SURFS type=\"array\"><PRO_E_SURF_CHAIN_SURF type=\"compound\"><PRO_E_SURF_CHAIN_REF type=\"selection\"></PRO_E_SURF_CHAIN_REF></PRO_E_SURF_CHAIN_SURF></PRO_E_SURF_CHAIN_REF_SURFS></PRO_E_SURF_CHAIN_CMPND><PRO_E_STD_SEC_BLN_VERTS type=\"selection\"></PRO_E_STD_SEC_BLN_VERTS></PRO_E_STD_SEC_SELECT>\n"
        "      <PRO_E_STD_SEC_SETUP_PLANE type=\"compound\"><PRO_E_STD_SEC_PLANE type=\"selection\"></PRO_E_STD_SEC_PLANE><PRO_E_STD_SEC_PLANE_VIEW_DIR type=\"int\">0</PRO_E_STD_SEC_PLANE_VIEW_DIR><PRO_E_STD_SEC_PLANE_ORIENT_DIR type=\"int\">0</PRO_E_STD_SEC_PLANE_ORIENT_DIR><PRO_E_STD_SEC_PLANE_ORIENT_REF type=\"selection\"></PRO_E_STD_SEC_PLANE_ORIENT_REF></PRO_E_STD_SEC_SETUP_PLANE>\n"
        "      <PRO_E_SKETCHER></PRO_E_SKETCHER>\n"
        "    </PRO_E_SWEEP_3D_EXT_SEC>\n"
        "    <PRO_E_DIRECTION_COMPOUND type=\"compound\"><PRO_E_DIRECTION_REFERENCE type=\"selection\"></PRO_E_DIRECTION_REFERENCE><PRO_E_DIRECTION_FLIP type=\"int\">0</PRO_E_DIRECTION_FLIP></PRO_E_DIRECTION_COMPOUND>\n"
        "    <PRO_E_SWEEP_3D_Y_DIR_OPT type=\"int\">0</PRO_E_SWEEP_3D_Y_DIR_OPT>\n"
        "    <PRO_E_SWEEP_3D_SEC_ORIGIN type=\"selection\"></PRO_E_SWEEP_3D_SEC_ORIGIN>\n"
        "    <PRO_E_SWEEP_3D_ORIGIN_OPT type=\"int\">0</PRO_E_SWEEP_3D_ORIGIN_OPT>\n"
        "  </PRO_E_SWEEP_3D_SECTION_CMP>\n"
        "  <PRO_E_HLSWP_HLX_CRV_OPT type=\"int\">0</PRO_E_HLSWP_HLX_CRV_OPT>\n"
        "  <PRO_E_SWEEP_3D_CONTAINER type=\"compound\">\n"
        "    <PRO_E_SWEEP_3D_TILT_AXIS_OPT type=\"int\">0</PRO_E_SWEEP_3D_TILT_AXIS_OPT>\n"
        "    <PRO_E_SWEEP_3D_TILT_ANGLE1 type=\"double\">0.000000</PRO_E_SWEEP_3D_TILT_ANGLE1>\n"
        "    <PRO_E_SWEEP_3D_TILT_ANGLE2 type=\"double\">0.000000</PRO_E_SWEEP_3D_TILT_ANGLE2>\n"
        "  </PRO_E_SWEEP_3D_CONTAINER>\n"
        "</PRO_E_FEATURE_TREE>\n",
        model_name, place_item.id, model_name, orient_item.id,
        model_name, place_item.id, model_name, orient_item.id,
        model_name, axis_item.id, pitch);

    fclose(xml_file);
    ProStringToWstring(xml_path_out, (char *)xml_path_utf8);
    if (debug_log != NULL && debug_log_size > 0)
    {
        _snprintf_s(
            debug_log,
            debug_log_size,
            _TRUNCATE,
            "; helical_xml_owner=%s.prt; plane_id=%d; orient_id=%d; axis_id=%d",
            model_name,
            place_item.id,
            orient_item.id,
            axis_item.id);
    }
    return PRO_TK_NO_ERROR;
}

static ProError CodexRunHelicalXmlFirstCreateCase(
    ProSolid solid,
    ProSelection model_sel,
    ProSelection place_plane_sel,
    ProSelection orient_ref_sel,
    ProSelection axis_sel,
    double pitch)
{
    ProError status = PRO_TK_NO_ERROR;
    ProErrorlist errors;
    ProElement xml_root = NULL;
    ProFeature feature;
    ProFeatureCreateOptions *opts = NULL;
    ProXMLErrorlist *xml_errors = NULL;
    ProPath xml_path;
    char xml_log[256] = "";
    char line[512];

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(xml_path, 0, sizeof(xml_path));

    CodexAppendDebugFile("helical_case_matrix=XML");

    status = CodexWriteHelicalXmlTemplate(
        solid,
        place_plane_sel,
        orient_ref_sel,
        axis_sel,
        pitch,
        xml_path,
        xml_log,
        sizeof(xml_log));
    snprintf(line, sizeof(line), "helical_xml_write_template=%d(%s)%s",
        (int)status, CodexErrorLabel(status), xml_log);
    CodexAppendDebugFile(line);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElemtreeFromXMLCreate(xml_path, &xml_root, &xml_errors);
    snprintf(line, sizeof(line), "helical_xml_read_tree=%d(%s)", (int)status, CodexErrorLabel(status));
    CodexAppendDebugFile(line);
    if (status != PRO_TK_NO_ERROR)
    {
        if (xml_errors != NULL)
        {
            _snprintf_s(line, sizeof(line), _TRUNCATE, "helical_xml_error_line=%d;col=%d",
                xml_errors[0].line_number, xml_errors[0].column_number);
            CodexAppendDebugFile(line);
        }
        goto cleanup;
    }

    status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    snprintf(line, sizeof(line), "helical_xml_prepare_create=%d(%s)", (int)status, CodexErrorLabel(status));
    CodexAppendDebugFile(line);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureWithoptionsCreate(model_sel, xml_root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    snprintf(line, sizeof(line), "helical_xml_create_incomplete=%d(%s)", (int)status, CodexErrorLabel(status));
    CodexAppendDebugFile(line);
    if (status != PRO_TK_NO_ERROR)
    {
        char err_line[512] = "";
        CodexAppendFeatureErrors(err_line, sizeof(err_line), &errors);
        if (err_line[0] != '\0') CodexAppendDebugFile(err_line);
    }

cleanup:
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (xml_errors != NULL) ProXmlerrorlistProarrayFree(&xml_errors);
    if (xml_root != NULL) ProElementFree(&xml_root);
    return status;
}

static ProError CodexFindFeatureSelectionFromFeatureId(
    ProSolid solid,
    int feature_id,
    ProSelection *feature_sel_out)
{
    ProError status;
    ProModelitem model_item;

    if (solid == NULL || feature_id < 0 || feature_sel_out == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *feature_sel_out = NULL;
    memset(&model_item, 0, sizeof(model_item));

    status = ProModelitemInit((ProMdl)solid, feature_id, PRO_FEATURE, &model_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    return ProSelectionAlloc(NULL, &model_item, feature_sel_out);
}

static ProError CodexBuildHelicalLinkedSketchSectionShell(
    ProElement parent,
    ProElemId section_elem_id,
    ProReference sketch_ref,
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

    if (parent == NULL || sketch_ref == NULL || plane_sel == NULL || orient_ref_sel == NULL || section_out == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *section_out = NULL;

    status = ProElementAlloc(section_elem_id, &section_elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(parent, NULL, section_elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_METHOD, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(section_elem, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SEC_USE_SKETCH, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(elem, sketch_ref);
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

static ProError CodexBuildHelicalFirstCreateMatrixRoot(
    ProElement *root_out,
    const wchar_t *feature_name,
    ProSelection plane_sel,
    ProSelection orient_ref_sel,
    ProReference axis_ref,
    double pitch,
    int include_hlswp_section,
    int include_std_section,
    int include_pitch_block)
{
    ProError status = PRO_TK_NO_ERROR;
    ProElement root = NULL;
    ProElement elem = NULL;

    (void)plane_sel;
    (void)orient_ref_sel;

    if (root_out == NULL || feature_name == NULL || axis_ref == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *root_out = NULL;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CUT, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEATURE_FORM, PRO_SWEEP, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_SWEEP_TYPE, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_FEATURE_NAME, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementWstringSet(elem, feature_name);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);

    if (status == PRO_TK_NO_ERROR && include_hlswp_section)
    {
        ProElement hlswp_section_elem = NULL;
        status = ProElementAlloc(PRO_E_HLSWP_SWP_SECTION, &hlswp_section_elem);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, hlswp_section_elem);
        if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_METHOD, PRO_SEC_SKETCH, &elem);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(hlswp_section_elem, NULL, elem);
    }

    if (status == PRO_TK_NO_ERROR && include_std_section)
    {
        ProElement std_section_elem = NULL;
        status = ProElementAlloc(PRO_E_STD_SECTION, &std_section_elem);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, std_section_elem);
        if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_METHOD, PRO_SEC_SKETCH, &elem);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(std_section_elem, NULL, elem);
    }

    if (status == PRO_TK_NO_ERROR && include_pitch_block)
    {
        ProElement hlswp_arr = NULL;
        ProElement hlswp_cmps = NULL;
        status = ProElementAlloc(PRO_E_HLSWP_ARR, &hlswp_arr);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, hlswp_arr);
        if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HLSWP_CMPS, &hlswp_cmps);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(hlswp_arr, NULL, hlswp_cmps);
        if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HLSWP_PITCH_REF, &elem);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(hlswp_cmps, NULL, elem);
        if (status == PRO_TK_NO_ERROR) status = CodexElementDouble(PRO_E_HLSWP_PITCH_VAL, pitch, &elem);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(hlswp_cmps, NULL, elem);
        if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_HLSWP_PITCH_REF_OPT, 0, &elem);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(hlswp_cmps, NULL, elem);
    }

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_REVOLVE_AXIS, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(elem, axis_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);

    if (status != PRO_TK_NO_ERROR)
    {
        if (root != NULL) ProElementFree(&root);
        return status;
    }

    *root_out = root;
    return PRO_TK_NO_ERROR;
}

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
    int include_pitch_block)
{
    ProError status = PRO_TK_NO_ERROR;
    ProError case_status = PRO_TK_NO_ERROR;
    ProElement root = NULL;
    ProElement created_tree = NULL;
    ProFeature feature;
    ProErrorlist errors;
    ProFeatureCreateOptions *opts = NULL;
    char line[256];

    memset(&feature, 0, sizeof(feature));
    memset(&errors, 0, sizeof(errors));

    snprintf(line, sizeof(line), "helical_case_matrix=%s", case_label);
    CodexAppendDebugFile(line);

    case_status = CodexBuildHelicalFirstCreateMatrixRoot(
        &root,
        feature_name,
        plane_sel,
        orient_ref_sel,
        axis_ref,
        pitch,
        include_hlswp_section,
        include_std_section,
        include_pitch_block);
    snprintf(line, sizeof(line), "helical_case_%s_root=%d(%s)", case_label, (int)case_status, CodexErrorLabel(case_status));
    CodexAppendDebugFile(line);
    if (case_status != PRO_TK_NO_ERROR) goto cleanup;

    case_status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (case_status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    snprintf(line, sizeof(line), "helical_case_%s_prepare_create=%d(%s)", case_label, (int)case_status, CodexErrorLabel(case_status));
    CodexAppendDebugFile(line);
    if (case_status != PRO_TK_NO_ERROR) goto cleanup;

    case_status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    snprintf(line, sizeof(line), "helical_case_%s_create_incomplete=%d(%s)", case_label, (int)case_status, CodexErrorLabel(case_status));
    CodexAppendDebugFile(line);
    if (case_status != PRO_TK_NO_ERROR)
    {
        char err_line[512] = "";
        CodexAppendFeatureErrors(err_line, sizeof(err_line), &errors);
        if (err_line[0] != '\0') CodexAppendDebugFile(err_line);
        goto cleanup;
    }

    case_status = ProFeatureElemtreeExtract(&feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_tree);
    snprintf(line, sizeof(line), "helical_case_%s_extract_tree=%d(%s)", case_label, (int)case_status, CodexErrorLabel(case_status));
    CodexAppendDebugFile(line);
    if (case_status == PRO_TK_NO_ERROR)
    {
        ProElement hlswp_sketch_element = NULL;
        ProSection hlswp_section = NULL;
        ProElement std_sketch_element = NULL;
        ProSection std_section = NULL;
        ProError probe_status;

        probe_status = CodexExtractHelicalSketchElementAndSection(
            created_tree,
            PRO_E_HLSWP_SWP_SECTION,
            &hlswp_sketch_element,
            &hlswp_section,
            "helical_case_probe_hlswp_sketcher");
        snprintf(line, sizeof(line), "helical_case_%s_probe_hlswp_section=%d(%s)", case_label, (int)probe_status, CodexErrorLabel(probe_status));
        CodexAppendDebugFile(line);

        probe_status = CodexExtractHelicalSketchElementAndSection(
            created_tree,
            PRO_E_STD_SECTION,
            &std_sketch_element,
            &std_section,
            "helical_case_probe_std_sketcher");
        snprintf(line, sizeof(line), "helical_case_%s_probe_std_section=%d(%s)", case_label, (int)probe_status, CodexErrorLabel(probe_status));
        CodexAppendDebugFile(line);
    }

cleanup:
    if (created_tree != NULL) ProFeatureElemtreeFree(&feature, created_tree);
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (root != NULL) ProElementFree(&root);
    status = case_status;
    return status;
}

