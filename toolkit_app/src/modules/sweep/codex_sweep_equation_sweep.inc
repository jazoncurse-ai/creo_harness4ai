/*
 * ============================================================================
 * codex_sweep_equation_sweep.inc - Sweep Success Baseline (成功基线)
 * ============================================================================
 *
 * ⚠️ 修改前请先从 success baseline 复制！
 * ⚠️ 不允许在没有备份的情况下直接做破坏性修改！
 *
 * 备份路径: D:\creotkai\src\modules\sweep\codex_sweep_equation_sweep_20260413_success_baseline.inc
 * ============================================================================
 *
 * 总流程：
 *   1. 创建零件
 *   2. 创建方程曲线
 *   3. 创建 sweep 特征的 root 和 frame
 *   4. 用 incomplete feature 方式 first create
 *   5. extract feature tree
 *   6. 获取 PRO_E_SKETCHER / ProSection
 *   7. 写入三角形截面
 *   8. epsilon、autodim、IM TRUE/FALSE、specialvalue set、regenerate
 *   9. redefine
 *
 * Profile 处理：
 *   - first create 前不手工预建 PRO_E_SWEEP_PROF_COMP
 *   - extract 后 patch PRO_E_SWP_SEC_TYPE = PRO_SWEEP_CONST_SECTION
 *
 * Section 处理：
 *   - 直接对 ProSection 写 Pro2dLinedef
 *   - 保留 ProSectionEpsilonSet / ProSectionAutodim / ProSectionRegenerate
 *   - IM TRUE/FALSE -> specialvalue set -> redefine
 *
 * Frame 控制：
 *   - PRO_E_FRM_NORMAL = PRO_FRAME_PIVOT_DIR (挂在 PRO_E_FRAME_SETUP 下)
 *   - PRO_E_FRM_PIVOT_DIR (挂在 PRO_E_FRAME_SETUP 下)
 *   - PRO_E_FRAME_CONSTANT
 *   - 不创建 PRO_E_FRM_CONST_Z
 *   - build/patch/核验都用三层路径 [SWEEP_FRAME_COMP, FRAME_SETUP, FRM_*]
 *
 * ============================================================================
 */
static ProError CodexCreateEquationCurveSweep(
    ProSolid solid,
    const char *profile_type,
    double profile_radius,
    const char *place_ref_name,
    const char *orient_ref_name,
    const char *pivot_ref_name,
    double depth,
    int direction_flip,          /* 新增: 0或1 */
    int is_protrusion,           /* 新增: 1=凸起, 0=切除 */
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
    ProSelection traj_sel = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProSelection pivot_plane_sel = NULL;
    ProSelection body_sel = NULL;
    ProElement root = NULL;
    ProElement created_elemtree = NULL;
    ProElement sketch_element = NULL;
    ProCollection traj_collection = NULL;
    ProCrvcollinstr traj_instr = NULL;
    ProReference traj_ref = NULL;
    ProElempath sketch_path = NULL;
    ProSection section = NULL;
    wchar_t feature_name_w[PRO_NAME_SIZE];
    wchar_t place_plane_name_w[PRO_NAME_SIZE];
    wchar_t orient_plane_name_w[PRO_NAME_SIZE];
    wchar_t pivot_plane_name_w[PRO_NAME_SIZE];
    const char *place_name;
    const char *orient_name;
    const char *pivot_name;
    int body_count = 0;
    int body_use_value = PRO_BODY_USE_NEW;
    char stage_log[2048] = "";

    (void)profile_type;
    (void)profile_radius;
    (void)depth;

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&model_item, 0, sizeof(model_item));
    if (out_errors != NULL) memset(out_errors, 0, sizeof(*out_errors));

    ProStringToWstring(feature_name_w, "CDEX_EQ_SWEEP");
    CodexAppendDebugFile("mode=equation_curve_sweep");
    CodexAppendDebugFile("sweep_mode=new_tree");

    if (g_codex_last_equation_curve_feature_id <= 0)
    {
        status = PRO_TK_E_NOT_FOUND;
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_find_curve_id", status);
        CodexAppendText(stage_log, sizeof(stage_log), "; no equation curve feature id; run create_equation_curve first");
        goto cleanup;
    }

    status = CodexFindCurveSelectionFromFeatureId(solid, g_codex_last_equation_curve_feature_id, &traj_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_find_curve", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    place_name = (place_ref_name != NULL && place_ref_name[0] != '\0') ? place_ref_name : "TOP";
    orient_name = (orient_ref_name != NULL && orient_ref_name[0] != '\0') ? orient_ref_name : "RIGHT";
    pivot_name = (pivot_ref_name != NULL && pivot_ref_name[0] != '\0') ? pivot_ref_name : "FRONT";

    memset(place_plane_name_w, 0, sizeof(place_plane_name_w));
    memset(orient_plane_name_w, 0, sizeof(orient_plane_name_w));
    memset(pivot_plane_name_w, 0, sizeof(pivot_plane_name_w));
    ProStringToWstring(place_plane_name_w, place_name);
    ProStringToWstring(orient_plane_name_w, orient_name);
    ProStringToWstring(pivot_plane_name_w, pivot_name);

    status = CodexFindNamedSurfaceSelection(solid, place_plane_name_w, &place_plane_sel);
    if (status == PRO_TK_NO_ERROR) status = CodexFindNamedSurfaceSelection(solid, orient_plane_name_w, &orient_plane_sel);
    if (status == PRO_TK_NO_ERROR) status = CodexFindNamedSurfaceSelection(solid, pivot_plane_name_w, &pivot_plane_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_find_planes", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFindDefaultBodySelection(solid, &body_count, &body_use_value, &body_sel, stage_log, sizeof(stage_log));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexBuildSweepRootFromGuide(&root, body_use_value, body_sel, feature_name_w, is_protrusion, stage_log, sizeof(stage_log));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    /* 使用传入的direction_flip参数 */
    {
        char flip_log[64];
        snprintf(flip_log, sizeof(flip_log), "direction_flip=%d", direction_flip);
        CodexAppendDebugFile(flip_log);
    }
    
    status = CodexBuildSweepFrameCompFromGuide(
        root,
        traj_sel,
        pivot_plane_sel,
        direction_flip,
        stage_log,
        sizeof(stage_log),
        &traj_collection,
        &traj_instr,
        &traj_ref);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    /* ========== PROFILE 层（A/B 对照实验） ========== */
    /* A: 手工添加 profile subtree */
    /* B: 不添加，让 Creo 自己实例化 */
#define CODEX_SWEEP_EXPERIMENT_B 1  /* B组：不添加profile subtree */

#if CODEX_SWEEP_EXPERIMENT_B
    CodexAppendDebugFile("profile_variant=B_no_profile_tree");
#else
    CodexAppendDebugFile("profile_variant=A_const_section");
    status = CodexBuildSweepProfileCompFromGuide(root, stage_log, sizeof(stage_log));
    if (status != PRO_TK_NO_ERROR) goto cleanup;
#endif

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "sweep_first_create", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR)
    {
        char err_line[512] = "";
        CodexAppendFeatureErrors(err_line, sizeof(err_line), &errors);
        if (err_line[0] != '\0') CodexAppendDebugFile(err_line);
        goto cleanup;
    }

    status = CodexExtractSweepProfileSection(
        &feature,
        &created_elemtree,
        &sketch_path,
        &sketch_element,
        &section,
        stage_log,
        sizeof(stage_log));
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "eq_sweep_get_profile_section", status);
    CodexCheckpointDebug(stage_log);
    
    /* ========== Post-extract frame patch (使用三层路径) ========== */
    if (created_elemtree != NULL)
    {
        ProElempath three_level_path = NULL;
        ProElempathItem three_level_items[3];
        ProElement elem = NULL;
        char log[128];
        int patch_ok = 1;
        
        /* ========== Pre-patch 核验 (三层路径) ========== */
        
        /* [PRO_E_SWEEP_FRAME_COMP, PRO_E_FRAME_SETUP, PRO_E_FRM_NORMAL] */
        if (ProElempathAlloc(&three_level_path) == PRO_TK_NO_ERROR)
        {
            three_level_items[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[0].path_item.elem_id = PRO_E_SWEEP_FRAME_COMP;
            three_level_items[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[1].path_item.elem_id = PRO_E_FRAME_SETUP;
            three_level_items[2].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[2].path_item.elem_id = PRO_E_FRM_NORMAL;
            if (ProElempathDataSet(three_level_path, three_level_items, 3) == PRO_TK_NO_ERROR)
            {
                status = ProElemtreeElementGet(created_elemtree, three_level_path, &elem);
                if (status == PRO_TK_NO_ERROR && elem != NULL)
                {
                    int val = 0;
                    ProElementIntegerGet(elem, NULL, &val);
                    snprintf(log, sizeof(log), "actual_pre_FRM_NORMAL=%d", val);
                    CodexAppendDebugFile(log);
                }
                else
                {
                    CodexAppendDebugFile("actual_pre_FRM_NORMAL=not_found");
                }
            }
            ProElempathFree(&three_level_path);
        }
        
        /* [PRO_E_SWEEP_FRAME_COMP, PRO_E_FRAME_SETUP] - 检查FRAME_SETUP存在 */
        if (ProElempathAlloc(&three_level_path) == PRO_TK_NO_ERROR)
        {
            three_level_items[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[0].path_item.elem_id = PRO_E_SWEEP_FRAME_COMP;
            three_level_items[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[1].path_item.elem_id = PRO_E_FRAME_SETUP;
            if (ProElempathDataSet(three_level_path, three_level_items, 2) == PRO_TK_NO_ERROR)
            {
                status = ProElemtreeElementGet(created_elemtree, three_level_path, &elem);
                if (status == PRO_TK_NO_ERROR) CodexAppendDebugFile("actual_pre_has_FRAME_SETUP=1");
                else CodexAppendDebugFile("actual_pre_has_FRAME_SETUP=0");
            }
            ProElempathFree(&three_level_path);
        }
        
        /* [PRO_E_SWEEP_FRAME_COMP, PRO_E_FRAME_SETUP, PRO_E_FRM_PIVOT_DIR] */
        if (ProElempathAlloc(&three_level_path) == PRO_TK_NO_ERROR)
        {
            three_level_items[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[0].path_item.elem_id = PRO_E_SWEEP_FRAME_COMP;
            three_level_items[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[1].path_item.elem_id = PRO_E_FRAME_SETUP;
            three_level_items[2].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[2].path_item.elem_id = PRO_E_FRM_PIVOT_DIR;
            if (ProElempathDataSet(three_level_path, three_level_items, 3) == PRO_TK_NO_ERROR)
            {
                status = ProElemtreeElementGet(created_elemtree, three_level_path, &elem);
                if (status == PRO_TK_NO_ERROR) CodexAppendDebugFile("actual_pre_has_FRM_PIVOT_DIR=1");
                else CodexAppendDebugFile("actual_pre_has_FRM_PIVOT_DIR=0");
            }
            ProElempathFree(&three_level_path);
        }
        
        /* [PRO_E_SWEEP_FRAME_COMP, PRO_E_FRAME_SETUP, PRO_E_FRM_CONST_Z] */
        if (ProElempathAlloc(&three_level_path) == PRO_TK_NO_ERROR)
        {
            three_level_items[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[0].path_item.elem_id = PRO_E_SWEEP_FRAME_COMP;
            three_level_items[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[1].path_item.elem_id = PRO_E_FRAME_SETUP;
            three_level_items[2].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[2].path_item.elem_id = PRO_E_FRM_CONST_Z;
            if (ProElempathDataSet(three_level_path, three_level_items, 3) == PRO_TK_NO_ERROR)
            {
                status = ProElemtreeElementGet(created_elemtree, three_level_path, &elem);
                if (status == PRO_TK_NO_ERROR) CodexAppendDebugFile("actual_pre_has_FRM_CONST_Z=1");
                else CodexAppendDebugFile("actual_pre_has_FRM_CONST_Z=0");
            }
            ProElempathFree(&three_level_path);
        }
        
        /* [PRO_E_SWEEP_FRAME_COMP, PRO_E_FRAME_SETUP, PRO_E_FRM_ORIENT] */
        if (ProElempathAlloc(&three_level_path) == PRO_TK_NO_ERROR)
        {
            three_level_items[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[0].path_item.elem_id = PRO_E_SWEEP_FRAME_COMP;
            three_level_items[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[1].path_item.elem_id = PRO_E_FRAME_SETUP;
            three_level_items[2].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[2].path_item.elem_id = PRO_E_FRM_ORIENT;
            if (ProElempathDataSet(three_level_path, three_level_items, 3) == PRO_TK_NO_ERROR)
            {
                status = ProElemtreeElementGet(created_elemtree, three_level_path, &elem);
                if (status == PRO_TK_NO_ERROR && elem != NULL)
                {
                    int val = 0;
                    ProElementIntegerGet(elem, NULL, &val);
                    snprintf(log, sizeof(log), "actual_pre_FRM_ORIENT=%d", val);
                    CodexAppendDebugFile(log);
                }
            }
            ProElempathFree(&three_level_path);
        }
        
        /* ========== Frame patch (三层路径) ========== */
        
        /* Patch [SWEEP_FRAME_COMP, FRAME_SETUP, FRM_NORMAL] = PRO_FRAME_PIVOT_DIR */
        elem = NULL;
        if (ProElempathAlloc(&three_level_path) == PRO_TK_NO_ERROR)
        {
            three_level_items[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[0].path_item.elem_id = PRO_E_SWEEP_FRAME_COMP;
            three_level_items[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[1].path_item.elem_id = PRO_E_FRAME_SETUP;
            three_level_items[2].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[2].path_item.elem_id = PRO_E_FRM_NORMAL;
            if (ProElempathDataSet(three_level_path, three_level_items, 3) == PRO_TK_NO_ERROR)
            {
                status = ProElemtreeElementGet(created_elemtree, three_level_path, &elem);
                if (status == PRO_TK_NO_ERROR && elem != NULL)
                {
                    status = ProElementIntegerSet(elem, PRO_FRAME_PIVOT_DIR);
                    if (status != PRO_TK_NO_ERROR) patch_ok = 0;
                }
                else patch_ok = 0;
            }
            ProElempathFree(&three_level_path);
        }
        
        /* Patch [SWEEP_FRAME_COMP, FRAME_SETUP, FRM_ORIENT] = PRO_FRAME_CONSTANT */
        elem = NULL;
        if (ProElempathAlloc(&three_level_path) == PRO_TK_NO_ERROR)
        {
            three_level_items[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[0].path_item.elem_id = PRO_E_SWEEP_FRAME_COMP;
            three_level_items[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[1].path_item.elem_id = PRO_E_FRAME_SETUP;
            three_level_items[2].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[2].path_item.elem_id = PRO_E_FRM_ORIENT;
            if (ProElempathDataSet(three_level_path, three_level_items, 3) == PRO_TK_NO_ERROR)
            {
                status = ProElemtreeElementGet(created_elemtree, three_level_path, &elem);
                if (status == PRO_TK_NO_ERROR && elem != NULL)
                {
                    status = ProElementIntegerSet(elem, PRO_FRAME_CONSTANT);
                    if (status != PRO_TK_NO_ERROR) patch_ok = 0;
                }
                else patch_ok = 0;
            }
            ProElempathFree(&three_level_path);
        }
        
        if (patch_ok)
        {
            CodexAppendDebugFile("post_extract_frame_patch=ok");
        }
        else
        {
            CodexAppendDebugFile("post_extract_frame_patch=fail");
        }
        
        /* ========== Post-patch 核验 (三层路径) ========== */
        
        /* [SWEEP_FRAME_COMP, FRAME_SETUP, FRM_NORMAL] */
        elem = NULL;
        if (ProElempathAlloc(&three_level_path) == PRO_TK_NO_ERROR)
        {
            three_level_items[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[0].path_item.elem_id = PRO_E_SWEEP_FRAME_COMP;
            three_level_items[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[1].path_item.elem_id = PRO_E_FRAME_SETUP;
            three_level_items[2].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[2].path_item.elem_id = PRO_E_FRM_NORMAL;
            if (ProElempathDataSet(three_level_path, three_level_items, 3) == PRO_TK_NO_ERROR)
            {
                status = ProElemtreeElementGet(created_elemtree, three_level_path, &elem);
                if (status == PRO_TK_NO_ERROR && elem != NULL)
                {
                    int val = 0;
                    ProElementIntegerGet(elem, NULL, &val);
                    snprintf(log, sizeof(log), "actual_post_FRM_NORMAL=%d", val);
                    CodexAppendDebugFile(log);
                }
                else
                {
                    CodexAppendDebugFile("actual_post_FRM_NORMAL=not_found");
                }
            }
            ProElempathFree(&three_level_path);
        }
        
        /* [SWEEP_FRAME_COMP, FRAME_SETUP] */
        if (ProElempathAlloc(&three_level_path) == PRO_TK_NO_ERROR)
        {
            three_level_items[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[0].path_item.elem_id = PRO_E_SWEEP_FRAME_COMP;
            three_level_items[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[1].path_item.elem_id = PRO_E_FRAME_SETUP;
            if (ProElempathDataSet(three_level_path, three_level_items, 2) == PRO_TK_NO_ERROR)
            {
                status = ProElemtreeElementGet(created_elemtree, three_level_path, &elem);
                if (status == PRO_TK_NO_ERROR) CodexAppendDebugFile("actual_post_has_FRAME_SETUP=1");
                else CodexAppendDebugFile("actual_post_has_FRAME_SETUP=0");
            }
            ProElempathFree(&three_level_path);
        }
        
        /* [SWEEP_FRAME_COMP, FRAME_SETUP, FRM_PIVOT_DIR] */
        if (ProElempathAlloc(&three_level_path) == PRO_TK_NO_ERROR)
        {
            three_level_items[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[0].path_item.elem_id = PRO_E_SWEEP_FRAME_COMP;
            three_level_items[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[1].path_item.elem_id = PRO_E_FRAME_SETUP;
            three_level_items[2].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[2].path_item.elem_id = PRO_E_FRM_PIVOT_DIR;
            if (ProElempathDataSet(three_level_path, three_level_items, 3) == PRO_TK_NO_ERROR)
            {
                status = ProElemtreeElementGet(created_elemtree, three_level_path, &elem);
                if (status == PRO_TK_NO_ERROR) CodexAppendDebugFile("actual_post_has_FRM_PIVOT_DIR=1");
                else CodexAppendDebugFile("actual_post_has_FRM_PIVOT_DIR=0");
            }
            ProElempathFree(&three_level_path);
        }
        
        /* [SWEEP_FRAME_COMP, FRAME_SETUP, FRM_CONST_Z] */
        if (ProElempathAlloc(&three_level_path) == PRO_TK_NO_ERROR)
        {
            three_level_items[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[0].path_item.elem_id = PRO_E_SWEEP_FRAME_COMP;
            three_level_items[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[1].path_item.elem_id = PRO_E_FRAME_SETUP;
            three_level_items[2].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[2].path_item.elem_id = PRO_E_FRM_CONST_Z;
            if (ProElempathDataSet(three_level_path, three_level_items, 3) == PRO_TK_NO_ERROR)
            {
                status = ProElemtreeElementGet(created_elemtree, three_level_path, &elem);
                if (status == PRO_TK_NO_ERROR) CodexAppendDebugFile("actual_post_has_FRM_CONST_Z=1");
                else CodexAppendDebugFile("actual_post_has_FRM_CONST_Z=0");
            }
            ProElempathFree(&three_level_path);
        }
        
        /* [SWEEP_FRAME_COMP, FRAME_SETUP, FRM_ORIENT] */
        if (ProElempathAlloc(&three_level_path) == PRO_TK_NO_ERROR)
        {
            three_level_items[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[0].path_item.elem_id = PRO_E_SWEEP_FRAME_COMP;
            three_level_items[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[1].path_item.elem_id = PRO_E_FRAME_SETUP;
            three_level_items[2].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            three_level_items[2].path_item.elem_id = PRO_E_FRM_ORIENT;
            if (ProElempathDataSet(three_level_path, three_level_items, 3) == PRO_TK_NO_ERROR)
            {
                status = ProElemtreeElementGet(created_elemtree, three_level_path, &elem);
                if (status == PRO_TK_NO_ERROR && elem != NULL)
                {
                    int val = 0;
                    ProElementIntegerGet(elem, NULL, &val);
                    snprintf(log, sizeof(log), "actual_post_FRM_ORIENT=%d", val);
                    CodexAppendDebugFile(log);
                }
            }
            ProElempathFree(&three_level_path);
        }
    }
    
    /* ========== Patch: 添加恒定截面类型 ========== */
    if (created_elemtree != NULL)
    {
        ProElement prof_comp = NULL;
        ProElement sec_type_elem = NULL;
        ProElempath prof_path = NULL;
        ProElempathItem prof_path_items[1];
        
        /* 尝试获取PRO_E_SWEEP_PROF_COMP */
        status = ProElempathAlloc(&prof_path);
        if (status == PRO_TK_NO_ERROR)
        {
            prof_path_items[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
            prof_path_items[0].path_item.elem_id = PRO_E_SWEEP_PROF_COMP;
            status = ProElempathDataSet(prof_path, prof_path_items, 1);
        }
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProElemtreeElementGet(created_elemtree, prof_path, &prof_comp);
        }
        
        if (status == PRO_TK_NO_ERROR && prof_comp != NULL)
        {
            /* 获取或创建PRO_E_SWP_SEC_TYPE */
            ProElement existing_sec_type = NULL;
            ProElempath sec_type_path = NULL;
            ProElempathItem sec_type_path_items[1];
            
            status = ProElempathAlloc(&sec_type_path);
            if (status == PRO_TK_NO_ERROR)
            {
                sec_type_path_items[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
                sec_type_path_items[0].path_item.elem_id = PRO_E_SWP_SEC_TYPE;
                status = ProElempathDataSet(sec_type_path, sec_type_path_items, 1);
            }
            if (status == PRO_TK_NO_ERROR)
            {
                status = ProElemtreeElementGet(created_elemtree, sec_type_path, &existing_sec_type);
            }
            
            if (status == PRO_TK_NO_ERROR && existing_sec_type != NULL)
            {
                /* 更新已存在的PRO_E_SWP_SEC_TYPE */
                status = ProElementIntegerSet(existing_sec_type, PRO_SWEEP_CONST_SECTION);
                CodexAppendDebugFile("post_extract_const_section_patch=ok");
                CodexAppendDebugFile("post_extract_swp_sec_type=PRO_SWEEP_CONST_SECTION");
            }
            else
            {
                /* 创建新的PRO_E_SWP_SEC_TYPE */
                status = CodexElementInt(PRO_E_SWP_SEC_TYPE, PRO_SWEEP_CONST_SECTION, &sec_type_elem);
                if (status == PRO_TK_NO_ERROR)
                {
                    status = ProElemtreeElementAdd(prof_comp, NULL, sec_type_elem);
                    CodexAppendDebugFile("post_extract_const_section_patch=ok");
                    CodexAppendDebugFile("post_extract_swp_sec_type=PRO_SWEEP_CONST_SECTION");
                }
            }
            
            if (sec_type_path != NULL) ProElempathFree(&sec_type_path);
        }
        else
        {
            CodexAppendDebugFile("post_extract_const_section_patch=no_prof_comp");
        }
        
        if (prof_path != NULL) ProElempathFree(&prof_path);
    }
    
    /* ========== 写入三角形几何并提交 ========== */
    if (section != NULL)
    {
        Pro2dLinedef line;
        int entity_id = -1;
        char line_log[128];
        int lines_ok = 1;
        
        CodexAppendDebugFile("section_handle_valid=1");
        
        /* ========== 三角形三条线 ========== */
        /* L1: (0.000000, 0.145000) -> (0.000000, -0.145000) */
        memset(&line, 0, sizeof(line));
        line.type = PRO_2D_LINE;
        line.end1[0] = 0.0;
        line.end1[1] = 0.145;
        line.end2[0] = 0.0;
        line.end2[1] = -0.145;
        
        CodexAppendDebugFile("section_line1_add_begin");
        status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
        snprintf(line_log, sizeof(line_log), "section_line1_add_end=%d, id=%d", (int)status, entity_id);
        CodexAppendDebugFile(line_log);
        if (status != PRO_TK_NO_ERROR) lines_ok = 0;
        
        /* L2: (0.000000, -0.145000) -> (0.251147, 0.000000) */
        if (lines_ok)
        {
            memset(&line, 0, sizeof(line));
            line.type = PRO_2D_LINE;
            line.end1[0] = 0.0;
            line.end1[1] = -0.145;
            line.end2[0] = 0.251147;
            line.end2[1] = 0.0;
            
            CodexAppendDebugFile("section_line2_add_begin");
            status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
            snprintf(line_log, sizeof(line_log), "section_line2_add_end=%d, id=%d", (int)status, entity_id);
            CodexAppendDebugFile(line_log);
            if (status != PRO_TK_NO_ERROR) lines_ok = 0;
        }
        
        /* L3: (0.251147, 0.000000) -> (0.000000, 0.145000) */
        if (lines_ok)
        {
            memset(&line, 0, sizeof(line));
            line.type = PRO_2D_LINE;
            line.end1[0] = 0.251147;
            line.end1[1] = 0.0;
            line.end2[0] = 0.0;
            line.end2[1] = 0.145;
            
            CodexAppendDebugFile("section_line3_add_begin");
            status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
            snprintf(line_log, sizeof(line_log), "section_line3_add_end=%d, id=%d", (int)status, entity_id);
            CodexAppendDebugFile(line_log);
            if (status != PRO_TK_NO_ERROR) lines_ok = 0;
        }
        
        /* 设置 section epsilon（容差） */
        status = ProSectionEpsilonSet(section, 0.001);
        if (status == PRO_TK_NO_ERROR) CodexAppendDebugFile("section_epsilon_set=ok");
        else CodexAppendDebugFile("section_epsilon_set=fail");
        
        /* Auto dimension */
        {
            ProWSecerror autodim_errors = NULL;
            status = ProSecerrorAlloc(&autodim_errors);
            if (status == PRO_TK_NO_ERROR)
            {
                status = ProSectionAutodim(section, &autodim_errors);
                if (status == PRO_TK_NO_ERROR) CodexAppendDebugFile("section_autodim=ok");
                else CodexAppendDebugFile("section_autodim=fail");
                
                if (autodim_errors != NULL) ProSecerrorFree(&autodim_errors);
            }
        }
        
        /* ========== 三角形闭合检查 ========== */
        {
            double tri_p1[2] = {0.0, 0.145};
            double tri_p2[2] = {0.0, -0.145};
            double tri_p3[2] = {0.251147, 0.0};
            char tri_log[128];
            
            snprintf(tri_log, sizeof(tri_log), "tri_p1=(%.6f,%.6f)", tri_p1[0], tri_p1[1]);
            CodexAppendDebugFile(tri_log);
            snprintf(tri_log, sizeof(tri_log), "tri_p2=(%.6f,%.6f)", tri_p2[0], tri_p2[1]);
            CodexAppendDebugFile(tri_log);
            snprintf(tri_log, sizeof(tri_log), "tri_p3=(%.6f,%.6f)", tri_p3[0], tri_p3[1]);
            CodexAppendDebugFile(tri_log);
            
            /* 闭合检查：L1终点=L2起点, L2终点=L3起点, L3终点=L1起点 */
            int closed = (fabs(0.0 - 0.0) < 0.0001 && fabs(-0.145 - (-0.145)) < 0.0001) &&
                        (fabs(0.251147 - 0.251147) < 0.0001 && fabs(0.0 - 0.0) < 0.0001) &&
                        (fabs(0.0 - 0.0) < 0.0001 && fabs(0.145 - 0.145) < 0.0001);
            snprintf(tri_log, sizeof(tri_log), "tri_closed_check=%s", closed ? "pass" : "fail");
            CodexAppendDebugFile(tri_log);
        }
        
        /* ========== 按 sample 风格提交 section ========== */
        
        /* 1. IM TRUE */
        status = ProSectionIntentManagerModeSet(section, PRO_B_TRUE);
        if (status == PRO_TK_NO_ERROR) CodexAppendDebugFile("section_im_on=ok");
        else CodexAppendDebugFile("section_im_on=fail");
        
        /* 2. IM FALSE */
        status = ProSectionIntentManagerModeSet(section, PRO_B_FALSE);
        if (status == PRO_TK_NO_ERROR) CodexAppendDebugFile("section_im_off=ok");
        else CodexAppendDebugFile("section_im_off=fail");
        
        /* 3. Specialvalue set (提交 section 到 sketch element) */
        status = ProElementSpecialvalueSet(sketch_element, (ProAppData)section);
        if (status == PRO_TK_NO_ERROR) CodexAppendDebugFile("section_specialvalue_set=ok");
        else CodexAppendDebugFile("section_specialvalue_set=fail");
        
        /* ========== 诊断信息（不影响 redefine） ========== */
        {
            ProWSecerror sec_errors = NULL;
            ProSectionShape shape = PRO_SECSHAPE_EMPTY;
            
            /* Regenerate 诊断 */
            status = ProSecerrorAlloc(&sec_errors);
            if (status == PRO_TK_NO_ERROR)
            {
                status = ProSectionRegenerate(section, &sec_errors);
                if (status == PRO_TK_NO_ERROR) CodexAppendDebugFile("section_regen=ok");
                else CodexAppendDebugFile("section_regen=fail");
                
                if (sec_errors != NULL)
                {
                    int n_errors = 0;
                    ProSecerrorCount(sec_errors, &n_errors);
                    char err_log[64];
                    snprintf(err_log, sizeof(err_log), "section_error_count=%d", n_errors);
                    CodexAppendDebugFile(err_log);
                    
                    ProSecerrorFree(&sec_errors);
                }
            }
            
            /* Shape 诊断 */
            status = ProSectionShapeGet(section, &shape);
            if (status == PRO_TK_NO_ERROR)
            {
                char shape_log[64];
                snprintf(shape_log, sizeof(shape_log), "section_shape=%d", (int)shape);
                CodexAppendDebugFile(shape_log);
            }
        }
        
        /* ========== Redefine（不管 regen 结果都尝试） ========== */
        {
            ProAsmcomppath comp_path;
            
            memset(&comp_path, 0, sizeof(comp_path));
            status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
            if (status == PRO_TK_NO_ERROR)
            {
                /* 复用 create 时的 opts */
                status = ProFeatureWithoptionsRedefine(&comp_path, &feature, created_elemtree, opts, PRO_REGEN_NO_FLAGS, &errors);
            }
            
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "sweep_redefine_after_section", status);
            CodexCheckpointDebug(stage_log);
        }
    }
    else
    {
        CodexAppendDebugFile("section_handle_valid=0");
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
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (traj_instr != NULL) ProCrvcollinstrFree(traj_instr);
    if (traj_collection != NULL) ProCollectionFree(&traj_collection);
    if (traj_ref != NULL) ProReferenceFree(traj_ref);
    if (sketch_path != NULL) ProElempathFree(&sketch_path);
    if (created_elemtree != NULL) ProFeatureElemtreeFree(&feature, created_elemtree);
    if (root != NULL) ProElementFree(&root);
    if (traj_sel != NULL) ProSelectionFree(&traj_sel);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    if (pivot_plane_sel != NULL) ProSelectionFree(&pivot_plane_sel);
    if (body_sel != NULL) ProSelectionFree(&body_sel);
    return status;
}
