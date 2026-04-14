static ProError CodexCreateHelicalSweepCutFromLoadedJson(
    ProSolid solid,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    char stage_log[512] = "";
    ProError status;

    CodexAppendDebugFile("mode=helical_sweep_cut_dispatch");
    CodexAppendDebugFile("mode=ordinary_sweep_from_equation_curve");
    status = CodexCreateCurveDrivenSweepCutFromLoadedJson(solid, out_errors, debug_log, debug_log_size);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "ordinary_sweep_from_equation_curve", status);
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

static ProError CodexBuildHelicalPathSectionShellFromTruth(
    ProElement parent,
    ProSelection plane_sel,
    ProSelection orient_ref_sel,
    ProElement *section_out)
{
    ProError status = PRO_TK_NO_ERROR;
    ProElement section_elem = NULL;
    ProElement setup_elem = NULL;
    ProElement select_elem = NULL;
    ProElement curve_collection = NULL;
    ProElement surf_chain = NULL;
    ProElement surf_chain_ref_surfs = NULL;
    ProElement surf_chain_surf = NULL;
    ProElement elem = NULL;

    if (parent == NULL || plane_sel == NULL || orient_ref_sel == NULL || section_out == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *section_out = NULL;

    status = ProElementAlloc(PRO_E_HLSWP_SWP_SECTION, &section_elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(parent, NULL, section_elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_METHOD, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(section_elem, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SEC_USE_SKETCH, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(section_elem, NULL, elem);

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_SELECT, &select_elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(section_elem, NULL, select_elem);

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_CURVE_COLLECTION_APPL, &curve_collection);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(select_elem, NULL, curve_collection);

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SURF_CHAIN_CMPND, &surf_chain);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(select_elem, NULL, surf_chain);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_SURF_CHAIN_METHOD, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(surf_chain, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SURF_CHAIN_REF_SURFS, &surf_chain_ref_surfs);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(surf_chain, NULL, surf_chain_ref_surfs);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SURF_CHAIN_SURF, &surf_chain_surf);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(surf_chain_ref_surfs, NULL, surf_chain_surf);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_SURF_CHAIN_REF, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(surf_chain_surf, NULL, elem);

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_BLN_VERTS, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(select_elem, NULL, elem);

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &setup_elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(section_elem, NULL, setup_elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementSelection(PRO_E_STD_SEC_PLANE, plane_sel, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(setup_elem, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(setup_elem, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(setup_elem, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementSelection(PRO_E_STD_SEC_PLANE_ORIENT_REF, orient_ref_sel, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(setup_elem, NULL, elem);

    if (status == PRO_TK_NO_ERROR) *section_out = section_elem;
    return status;
}

static ProError CodexBuildSweepFrameCompMinimal(
    ProElement parent,
    ProSelection orient_ref_sel,
    ProElement *frame_out)
{
    ProError status = PRO_TK_NO_ERROR;
    ProElement frame_comp = NULL;
    ProElement frm_opt_traj = NULL;
    ProElement opt_traj = NULL;
    ProElement frame_setup = NULL;
    ProElement frm_pivot_dir = NULL;
    ProElement dir_comp = NULL;
    ProElement frm_norm_surf = NULL;
    ProElement elem = NULL;

    if (parent == NULL || orient_ref_sel == NULL || frame_out == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *frame_out = NULL;

    /* 1. 锟斤拷锟斤拷扫锟斤拷锟斤拷锟斤拷锟?*/
    status = ProElementAlloc(PRO_E_SWEEP_FRAME_COMP, &frame_comp);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(parent, NULL, frame_comp);

    /* 2. 锟斤拷锟斤拷锟斤拷选锟届迹锟斤拷锟斤拷 */
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_FRM_OPT_TRAJ, &frm_opt_traj);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_comp, NULL, frm_opt_traj);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_OPT_TRAJ, &opt_traj);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frm_opt_traj, NULL, opt_traj);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_METHOD, PRO_SEC_SELECT, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(opt_traj, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_SELECT, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(opt_traj, NULL, elem);
    if (status == PRO_TK_NO_ERROR)
    {
        ProElement curve_collection = NULL;
        status = ProElementAlloc(PRO_E_STD_CURVE_COLLECTION_APPL, &curve_collection);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem, NULL, curve_collection);
    }

    /* 3. 锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟?- 锟斤拷平锟斤拷锟斤拷坪锟斤拷锟?*/
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_FRAME_SETUP, &frame_setup);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_comp, NULL, frame_setup);
    
    /* 3.1 锟斤拷锟斤拷模式: PRO_FRAME_PIVOT_DIR (512) - 使锟斤拷锟斤拷锟结方锟斤拷 */
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FRM_NORMAL, PRO_FRAME_PIVOT_DIR, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_setup, NULL, elem);
    
    /* 3.2 锟斤拷锟结方锟斤拷锟斤拷锟斤拷 */
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_FRM_PIVOT_DIR, &frm_pivot_dir);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_setup, NULL, frm_pivot_dir);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_DIRECTION_COMPOUND, &dir_comp);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frm_pivot_dir, NULL, dir_comp);
    if (status == PRO_TK_NO_ERROR) status = CodexElementSelection(PRO_E_DIRECTION_REFERENCE, orient_ref_sel, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(dir_comp, NULL, elem);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_DIRECTION_FLIP, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(dir_comp, NULL, elem);
    
    /* 3.3 锟姐定Z锟斤拷锟斤拷 (锟斤拷选) */
    ProElement *frm_const_z = NULL;
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_FRM_CONST_Z, &frm_const_z);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_setup, NULL, frm_const_z);
    
    /* 3.4 锟斤拷锟芥方锟斤拷: PRO_FRAME_CONSTANT (3) - 锟姐定锟斤拷锟斤拷 */
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FRM_ORIENT, PRO_FRAME_CONSTANT, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_setup, NULL, elem);
    
    /* 3.5 锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷 (锟斤拷选) */
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_FRM_NORM_SURF, &frm_norm_surf);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(frame_setup, NULL, frm_norm_surf);

    if (status == PRO_TK_NO_ERROR) *frame_out = frame_comp;
    return status;
}

static ProError CodexRunHelicalFirstCreateVariant(
    ProSelection model_sel,
    ProSelection place_plane_sel,
    ProSelection orient_plane_sel,
    ProReference axis_ref,
    const char *variant_label,
    int include_axis,
    int include_std_section,
    int include_axis_opt)
{
    ProError status = PRO_TK_NO_ERROR;
    ProErrorlist errors;
    ProFeature feature;
    ProFeatureCreateOptions *opts = NULL;
    ProElement root = NULL;
    ProElement elem = NULL;
    ProElement path_comp = NULL;
    ProElement std_comp = NULL;
    ProElement frame_comp = NULL;
    int root_child_index = 0;
    char line[256];
    wchar_t feature_name[PRO_NAME_SIZE];

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    ProStringToWstring(feature_name, "");

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CUT, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR)
    {
        ++root_child_index;
        snprintf(line, sizeof(line), "helical_%s_root_child[%d]=id:%d;value_type:int;value:%d;child_count:0",
            variant_label, root_child_index, (int)PRO_E_FEATURE_TYPE, (int)PRO_FEAT_PROTRUSION);
        CodexAppendDebugFile(line);
    }
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEATURE_FORM, PRO_SWEEP, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR)
    {
        ++root_child_index;
        snprintf(line, sizeof(line), "helical_%s_root_child[%d]=id:%d;value_type:int;value:%d;child_count:0",
            variant_label, root_child_index, (int)PRO_E_FEATURE_FORM, (int)PRO_SWEEP);
        CodexAppendDebugFile(line);
    }
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_SWEEP_TYPE, 0, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR)
    {
        ++root_child_index;
        snprintf(line, sizeof(line), "helical_%s_root_child[%d]=id:%d;value_type:int;value:%d;child_count:0",
            variant_label, root_child_index, (int)PRO_E_SWEEP_TYPE, 0);
        CodexAppendDebugFile(line);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_FEATURE_NAME, &elem);
    if (status == PRO_TK_NO_ERROR) status = ProElementWstringSet(elem, feature_name);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
    if (status == PRO_TK_NO_ERROR)
    {
        ++root_child_index;
        snprintf(line, sizeof(line), "helical_%s_root_child[%d]=id:%d;value_type:wstring;value:\"\";child_count:0",
            variant_label, root_child_index, (int)PRO_E_STD_FEATURE_NAME);
        CodexAppendDebugFile(line);
    }

    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexBuildHelicalPathSectionShellFromTruth(root, place_plane_sel, orient_plane_sel, &path_comp);
        if (status == PRO_TK_NO_ERROR)
        {
            ++root_child_index;
            snprintf(line, sizeof(line), "helical_%s_root_child[%d]=id:%d;value_type:compound;value:truth_path_section_shell;child_count:5",
                variant_label, root_child_index, (int)PRO_E_HLSWP_SWP_SECTION);
            CodexAppendDebugFile(line);
        }
    }

    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexBuildSweepFrameCompMinimal(root, orient_plane_sel, &frame_comp);
        if (status == PRO_TK_NO_ERROR)
        {
            ++root_child_index;
            snprintf(line, sizeof(line), "helical_%s_root_child[%d]=id:%d;value_type:compound;value:min_sweep_frame_comp;child_count:2",
                variant_label, root_child_index, (int)PRO_E_SWEEP_FRAME_COMP);
            CodexAppendDebugFile(line);
        }
    }

    if (status == PRO_TK_NO_ERROR && include_std_section)
    {
        status = CodexBuildHelicalSectionShell(
            root,
            PRO_E_STD_SECTION,
            place_plane_sel,
            0,
            0,
            orient_plane_sel,
            &std_comp);
        if (status == PRO_TK_NO_ERROR)
        {
            ++root_child_index;
            snprintf(line, sizeof(line), "helical_%s_root_child[%d]=id:%d;value_type:compound;value:min_std_section_shell;child_count:2",
                variant_label, root_child_index, (int)PRO_E_STD_SECTION);
            CodexAppendDebugFile(line);
        }
    }

    if (status == PRO_TK_NO_ERROR && include_axis)
    {
        status = ProElementAlloc(PRO_E_REVOLVE_AXIS, &elem);
        if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(elem, axis_ref);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
        if (status == PRO_TK_NO_ERROR)
        {
            ++root_child_index;
            snprintf(line, sizeof(line), "helical_%s_root_child[%d]=id:%d;value_type:reference;value:axis_ref;child_count:0",
                variant_label, root_child_index, (int)PRO_E_REVOLVE_AXIS);
            CodexAppendDebugFile(line);
        }
    }

    if (status == PRO_TK_NO_ERROR && include_axis && include_axis_opt)
    {
        status = CodexElementInt(PRO_E_REVOLVE_AXIS_OPT, -1, &elem);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, elem);
        if (status == PRO_TK_NO_ERROR)
        {
            ++root_child_index;
            snprintf(line, sizeof(line), "helical_%s_root_child[%d]=id:%d;value_type:int;value:%d;child_count:0",
                variant_label, root_child_index, (int)PRO_E_REVOLVE_AXIS_OPT, -1);
            CodexAppendDebugFile(line);
        }
    }

    snprintf(line, sizeof(line), "helical_first_create_variant=%s", variant_label);
    CodexAppendDebugFile(line);

    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    snprintf(line, sizeof(line), "helical_%s_create_incomplete=%d(%s)", variant_label, (int)status, CodexErrorLabel(status));
    CodexAppendDebugFile(line);
    if (status != PRO_TK_NO_ERROR)
    {
        char errs[256] = "";
        CodexAppendFeatureErrors(errs, sizeof(errs), &errors);
        if (errs[0] != '\0') CodexAppendDebugFile(errs);
    }

    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR)
    {
        if (root != NULL) ProElementFree(&root);
    }
    else
    {
        CodexAppendDebugFile("helical_variant_skip_root_free_on_failure=1");
    }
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
    ProSelection pivot_plane_sel = NULL;
    ProSelection axis_sel = NULL;
    ProSelection proj_refs[1] = {NULL};
    ProElement root = NULL;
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
    int projected_ref_ids[2] = {-1, -1};
    char stage_log[4096] = "";
    ProError variant_status = PRO_TK_NO_ERROR;

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&model_item, 0, sizeof(model_item));
    memset(&comp_path, 0, sizeof(comp_path));
    if (out_errors != NULL) memset(out_errors, 0, sizeof(*out_errors));

    ProStringToWstring(feature_name, "");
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

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    variant_status = CodexRunHelicalFirstCreateVariant(
        model_sel,
        place_plane_sel,
        orient_plane_sel,
        axis_ref,
        "variant_path_only",
        0,
        0,
        0);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_variant_path_only", variant_status);
    CodexCheckpointDebug(stage_log);

    status = CodexRunHelicalFirstCreateVariant(
        model_sel,
        place_plane_sel,
        orient_plane_sel,
        axis_ref,
        "variant_path_with_axis",
        1,
        0,
        0);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_variant_path_with_axis", status);
    CodexCheckpointDebug(stage_log);

    variant_status = CodexRunHelicalFirstCreateVariant(
        model_sel,
        place_plane_sel,
        orient_plane_sel,
        axis_ref,
        "variant_path_with_std",
        0,
        1,
        0);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_variant_path_with_std", variant_status);
    CodexCheckpointDebug(stage_log);

    status = CodexRunHelicalFirstCreateVariant(
        model_sel,
        place_plane_sel,
        orient_plane_sel,
        axis_ref,
        "variant_path_with_std_axis",
        1,
        1,
        0);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_variant_path_with_std_axis", status);
    CodexCheckpointDebug(stage_log);

    if (variant_status == PRO_TK_NO_ERROR || status == PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("helical_first_create_probe_succeeded_but_full_flow_not_enabled_for_this_variant");
        status = PRO_TK_GENERAL_ERROR;
    }
    goto cleanup;

    status = ProFeatureElemtreeExtract(&feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_tree);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_extract_after_create", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexExtractHelicalSketchElementAndSection(
        created_tree,
        PRO_E_HLSWP_SWP_SECTION,
        &sketch_path_elem,
        &hlswp_section,
        "hlswp_section_sketcher_ptr");
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_get_path_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexExtractHelicalSketchElementAndSection(
        created_tree,
        PRO_E_STD_SECTION,
        &sketch_profile_elem,
        &std_section,
        "std_section_sketcher_ptr");
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_get_profile_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFindNamedProjectionPlaneSelection(solid, orient_plane_name, &proj_refs[0]);
    if (status == PRO_TK_NO_ERROR) status = ProSectionEntityFromProjection(hlswp_section, proj_refs[0], &projected_ref_ids[0]);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendText(stage_log, sizeof(stage_log), "; helical_path_proj0_skip");
        status = PRO_TK_NO_ERROR;
    }
    status = CodexProjectSecondaryReferencePlane(solid, hlswp_section, place_plane_name, orient_plane_name, &projected_ref_ids[1]);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendText(stage_log, sizeof(stage_log), "; helical_path_proj1_skip");
        status = PRO_TK_NO_ERROR;
    }

    status = CodexPopulateHelicalPathSectionMinimal(hlswp_section, stage_log, sizeof(stage_log));
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_define_path", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexPopulateHelicalProfileTriangleMinimal(std_section, stage_log, sizeof(stage_log));
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_define_profile", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexValidateHelicalClosedProfileSection(std_section, "helical_profile", stage_log, sizeof(stage_log));
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_validate_profile", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementSpecialvalueSet(sketch_path_elem, (ProAppData)hlswp_section);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueSet(sketch_profile_elem, (ProAppData)std_section);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
    if (status == PRO_TK_NO_ERROR) redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsRedefine(&comp_path, &feature, created_tree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "helical_redefine", status);
    CodexCheckpointDebug(stage_log);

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
    if (proj_refs[0] != NULL) ProSelectionFree(&proj_refs[0]);
    return status;
}

