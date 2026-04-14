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
    ProSelection pivot_plane_sel = NULL;
    ProElement root = NULL;
    ProElement elem = NULL;
    ProElement frame_comp = NULL;
    ProElement frame_traj_arr = NULL;
    ProElement frame_traj = NULL;
    ProElement frame_traj_use_sketch = NULL;
    ProElement frame_traj_select = NULL;
    ProElement frame_curve_collection = NULL;
    ProElement frame_setup = NULL;
    ProElement frame_pivot_dir = NULL;
    ProElement frame_pivot_dir_comp = NULL;
    ProElement frame_const_z = NULL;
    ProElement frame_const_z_comp = NULL;
    ProElement frame_norm_surf = NULL;
    ProElement frame_norm_surf_chain = NULL;
    ProElement frame_norm_surf_ref_surfs = NULL;
    ProElement frame_start_x = NULL;
    ProElement frame_start_x_comp = NULL;
    ProElement profile_comp = NULL;
    ProElement profile_sec_type = NULL;
    ProElement profile_sec_pnt = NULL;
    ProElement profile_section = NULL;
    ProElement profile_use_sketch = NULL;
    ProElement profile_std_select = NULL;
    ProElement profile_curve_collection = NULL;
    ProElement profile_surf_chain = NULL;
    ProElement profile_surf_chain_ref_surfs = NULL;
    ProElement profile_setup_plane = NULL;
    ProElement sweep_attr = NULL;
    ProElement sweep_3d_section_cmp = NULL;
    ProElement sweep_3d_ext_sec = NULL;
    ProElement sweep_3d_ext_use_sketch = NULL;
    ProElement sweep_3d_ext_std_select = NULL;
    ProElement sweep_3d_ext_curve_collection = NULL;
    ProElement sweep_3d_ext_surf_chain = NULL;
    ProElement sweep_3d_ext_surf_chain_ref_surfs = NULL;
    ProElement sweep_3d_ext_setup_plane = NULL;
    ProElement sweep_3d_dir_comp = NULL;
    ProElement sweep_3d_container = NULL;
    ProElement created_elemtree = NULL;
    ProElement sketch_element = NULL;
    ProCollection traj_collection = NULL;
    ProCollection profile_collection = NULL;
    ProCrvcollinstr traj_instr = NULL;
    ProReference traj_ref = NULL;
    ProElempath sketch_path = NULL;
    ProElempathItem sketch_path_items[3];
    ProSection section = NULL;
    ProSection copied_section = NULL;
    ProAsmcomppath comp_path;
    ProValueDataType sketcher_value_type = PRO_VALUE_TYPE_INT;
    int n_sections = 0;
    int sec_index;
    ProError copy_status = PRO_TK_NO_ERROR;
    char ptr_log[256];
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

    CodexAppendDebugFile("mode=curve_driven_sweep_from_equation_curve");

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
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_SWEEP_TYPE, 0, &elem);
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
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SEC_USE_SKETCH, &frame_traj_use_sketch);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_traj, NULL, frame_traj_use_sketch);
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
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FRM_NORMAL, PRO_FRAME_PIVOT_DIR, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_setup, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_FRM_PIVOT_DIR, &frame_pivot_dir);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_setup, NULL, frame_pivot_dir);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_DIRECTION_COMPOUND, &frame_pivot_dir_comp);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_pivot_dir, NULL, frame_pivot_dir_comp);
    if (status == PRO_TK_NO_ERROR) status = CodexElementSelection(PRO_E_DIRECTION_REFERENCE, orient_plane_sel, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_pivot_dir_comp, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_DIRECTION_FLIP, 1, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_pivot_dir_comp, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_FRM_CONST_Z, &frame_const_z);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_setup, NULL, frame_const_z);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_DIRECTION_COMPOUND, &frame_const_z_comp);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_const_z, NULL, frame_const_z_comp);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_DIRECTION_REFERENCE, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_const_z_comp, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_DIRECTION_FLIP, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_const_z_comp, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FRM_Z_CHOICE_BTN, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_setup, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FRM_ORIENT, PRO_FRAME_CONSTANT, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_setup, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_FRM_NORM_SURF, &frame_norm_surf);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_setup, NULL, frame_norm_surf);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SURF_CHAIN_CMPND, &frame_norm_surf_chain);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_norm_surf, NULL, frame_norm_surf_chain);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_SURF_CHAIN_METHOD, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_norm_surf_chain, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SURF_CHAIN_REF_SURFS, &frame_norm_surf_ref_surfs);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_norm_surf_chain, NULL, frame_norm_surf_ref_surfs);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FRM_NORM_SURF_SIDE, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_norm_surf, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FRM_USER_X, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_setup, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_FRM_START_X, &frame_start_x);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_setup, NULL, frame_start_x);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_DIRECTION_COMPOUND, &frame_start_x_comp);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_start_x, NULL, frame_start_x_comp);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_DIRECTION_REFERENCE, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_start_x_comp, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_DIRECTION_FLIP, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_start_x_comp, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FRM_X_CHOICE_BTN, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_setup, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_FRM_TRAJS_APPENDIX, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_comp, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "sweep_frame_comp", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_EXT_SURF_CUT_SOLID_TYPE, PRO_SWEEP_FEAT_TYPE_SOLID, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_REMOVE_MATERIAL, PRO_SWEEP_MATERIAL_ADD, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEAT_FORM_IS_THIN, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_MATRLSIDE, 2, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementDouble(PRO_E_THICKNESS, 0.0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SWEEP_PROF_COMP, &profile_comp);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_profile_alloc_comp", status);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, profile_comp);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_profile_add_comp", status);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_SWP_SEC_TYPE, 8388608, &profile_sec_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_profile_sec_type_elem", status);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(profile_comp, NULL, profile_sec_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_profile_sec_type_add", status);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SWP_SEC_PNT, &profile_sec_pnt);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_profile_sec_pnt_alloc", status);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(profile_comp, NULL, profile_sec_pnt);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_profile_sec_pnt_add", status);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_SWP_SEC_PNT_CHOICE, 0, &elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_profile_sec_pnt_choice_elem", status);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(profile_sec_pnt, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_profile_sec_pnt_choice_add", status);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SWP_SEC_PNT_REF, &elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_profile_sec_pnt_ref_alloc", status);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(profile_sec_pnt, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_profile_sec_pnt_ref_add", status);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SWEEP_SECTION, &profile_section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_profile_section_alloc", status);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(profile_comp, NULL, profile_section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_profile_section_add", status);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_METHOD, PRO_SEC_SKETCH, &elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_profile_method_elem", status);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(profile_section, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_profile_method_add", status);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SWP_ATTR, &sweep_attr);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_swp_attr_alloc", status);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, sweep_attr);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_swp_attr_add", status);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_END_SRF_ATTR, 0, &elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_end_srf_attr_elem", status);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_attr, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_end_srf_attr_add", status);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_SWP_INNER_SRF, 0, &elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_inner_srf_elem", status);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_attr, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_inner_srf_add", status);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_SWP_MERGE_ENDS, 0, &elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_merge_ends_elem", status);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_attr, NULL, elem);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_merge_ends_add", status);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_SWEEP_2D3D, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SWEEP_3D_SECTION_CMP, &sweep_3d_section_cmp);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, sweep_3d_section_cmp);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_SWEEP_3D_SEC_TYPE, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_3d_section_cmp, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SWEEP_3D_EXT_SEC, &sweep_3d_ext_sec);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_3d_section_cmp, NULL, sweep_3d_ext_sec);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_METHOD, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_3d_ext_sec, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SEC_USE_SKETCH, &sweep_3d_ext_use_sketch);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_3d_ext_sec, NULL, sweep_3d_ext_use_sketch);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_SELECT, &sweep_3d_ext_std_select);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_3d_ext_sec, NULL, sweep_3d_ext_std_select);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_CURVE_COLLECTION_APPL, &sweep_3d_ext_curve_collection);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_3d_ext_std_select, NULL, sweep_3d_ext_curve_collection);
    if (status == PRO_TK_NO_ERROR) status = ProElementCollectionSet(sweep_3d_ext_curve_collection, NULL);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SURF_CHAIN_CMPND, &sweep_3d_ext_surf_chain);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_3d_ext_std_select, NULL, sweep_3d_ext_surf_chain);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_SURF_CHAIN_METHOD, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_3d_ext_surf_chain, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SURF_CHAIN_REF_SURFS, &sweep_3d_ext_surf_chain_ref_surfs);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_3d_ext_surf_chain, NULL, sweep_3d_ext_surf_chain_ref_surfs);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_BLN_VERTS, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_3d_ext_std_select, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &sweep_3d_ext_setup_plane);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_3d_ext_sec, NULL, sweep_3d_ext_setup_plane);
    if (status == PRO_TK_NO_ERROR) status = CodexElementSelection(PRO_E_STD_SEC_PLANE, place_plane_sel, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_3d_ext_setup_plane, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_3d_ext_setup_plane, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_3d_ext_setup_plane, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementSelection(PRO_E_STD_SEC_PLANE_ORIENT_REF, orient_plane_sel, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_3d_ext_setup_plane, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_DIRECTION_COMPOUND, &sweep_3d_dir_comp);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_3d_section_cmp, NULL, sweep_3d_dir_comp);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_DIRECTION_REFERENCE, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_3d_dir_comp, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_DIRECTION_FLIP, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_3d_dir_comp, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_SWEEP_3D_Y_DIR_OPT, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_3d_section_cmp, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SWEEP_3D_SEC_ORIGIN, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_3d_section_cmp, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_SWEEP_3D_ORIGIN_OPT, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_3d_section_cmp, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SWEEP_3D_CONTAINER, &sweep_3d_container);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, sweep_3d_container);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_SWEEP_3D_TILT_AXIS_OPT, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_3d_container, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementDouble(PRO_E_SWEEP_3D_TILT_ANGLE1, 0.0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_3d_container, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementDouble(PRO_E_SWEEP_3D_TILT_ANGLE2, 0.0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(sweep_3d_container, NULL, elem);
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

    {
        ProBoolean intent_manager_is_used = PRO_B_FALSE;
        Pro2dLinedef line;
        int entity_id = -1;
        char line_log[256];
        const double tri[3][4] = {
            {0.0, -0.15, 0.259808, 0.0},
            {0.259808, 0.0, 0.0, 0.15},
            {0.0, 0.15, 0.0, -0.15}
        };

        ProError im_status = ProSectionIntentManagerModeGet(section, &intent_manager_is_used);
        snprintf(line_log, sizeof(line_log), "curve_sweep_profile_intent_manager_get=%d(%s);value=%d",
                 (int)im_status, CodexErrorLabel(im_status), (int)intent_manager_is_used);
        CodexAppendDebugFile(line_log);
        if (im_status == PRO_TK_NO_ERROR && intent_manager_is_used == PRO_B_TRUE)
        {
            im_status = ProSectionIntentManagerModeSet(section, PRO_B_FALSE);
            snprintf(line_log, sizeof(line_log), "curve_sweep_profile_intent_manager_set=%d(%s)",
                     (int)im_status, CodexErrorLabel(im_status));
            CodexAppendDebugFile(line_log);
        }

        memset(&line, 0, sizeof(line));
        line.type = PRO_2D_LINE;

        for (entity_index = 0; entity_index < 3 && status == PRO_TK_NO_ERROR; ++entity_index)
        {
            line.end1[0] = tri[entity_index][0];
            line.end1[1] = tri[entity_index][1];
            line.end2[0] = tri[entity_index][2];
            line.end2[1] = tri[entity_index][3];
            snprintf(line_log, sizeof(line_log),
                     "curve_sweep_profile_add_line_%d_begin=(%.6f,%.6f)->(%.6f,%.6f)",
                     entity_index + 1, line.end1[0], line.end1[1], line.end2[0], line.end2[1]);
            CodexAppendDebugFile(line_log);
            status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
            snprintf(line_log, sizeof(line_log),
                     "curve_sweep_profile_add_line_%d_end=%d(%s);id=%d",
                     entity_index + 1, (int)status, CodexErrorLabel(status), entity_id);
            CodexAppendDebugFile(line_log);
            if (status == PRO_TK_NO_ERROR && first_line_id < 0)
            {
                first_line_id = entity_id;
                first_start_x = line.end1[0];
                first_start_y = line.end1[1];
                first_line_length = sqrt((line.end2[0] - line.end1[0]) * (line.end2[0] - line.end1[0]) +
                                         (line.end2[1] - line.end1[1]) * (line.end2[1] - line.end1[1]));
            }
        }
    }

    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexValidateHelicalClosedProfileSection(
            section,
            "curve_sweep_profile",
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

