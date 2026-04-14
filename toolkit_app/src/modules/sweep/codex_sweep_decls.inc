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

static ProError CodexCreateEquationCurveSweep(
    ProSolid solid,
    const char *profile_type,
    double profile_radius,
    const char *place_ref_name,
    const char *orient_ref_name,
    const char *pivot_ref_name,
    double depth,
    int direction_flip,
    int is_protrusion,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size);

static ProError CodexFindDefaultBodySelection(
    ProSolid solid,
    int *body_count_out,
    int *body_use_out,
    ProSelection *body_sel_out,
    char *debug_log,
    size_t debug_log_size);

static ProError CodexBuildSweepRootFromGuide(
    ProElement *root_out,
    int body_use_value,
    ProSelection body_sel,
    wchar_t *feature_name_w,
    int is_protrusion,
    char *debug_log,
    size_t debug_log_size);

static ProError CodexBuildSweepFrameCompFromGuide(
    ProElement root,
    ProSelection traj_sel,
    ProSelection pivot_plane_sel,
    int direction_flip,
    char *debug_log,
    size_t debug_log_size,
    ProCollection *traj_collection_out,
    ProCrvcollinstr *traj_instr_out,
    ProReference *traj_ref_out);

static ProError CodexBuildSweepProfileCompFromGuide(
    ProElement root,
    char *debug_log,
    size_t debug_log_size);

static ProError CodexExtractSweepProfileSection(
    ProFeature *feature,
    ProElement *created_elemtree_out,
    ProElempath *sketch_path_out,
    ProElement *sketch_element_out,
    ProSection *section_out,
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

static ProError CodexBuildHelicalPathSectionShellFromTruth(
    ProElement parent,
    ProSelection plane_sel,
    ProSelection orient_ref_sel,
    ProElement *section_out);

static ProError CodexBuildSweepFrameCompMinimal(
    ProElement parent,
    ProSelection orient_ref_sel,
    ProElement *frame_out);

static ProError CodexRunHelicalFirstCreateVariant(
    ProSelection model_sel,
    ProSelection place_plane_sel,
    ProSelection orient_plane_sel,
    ProReference axis_ref,
    const char *variant_label,
    int include_axis,
    int include_std_section,
    int include_axis_opt);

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

static ProError CodexFindFeatureSelectionFromFeatureId(
    ProSolid solid,
    int feature_id,
    ProSelection *feature_sel_out);

static ProError CodexBuildHelicalLinkedSketchSectionShell(
    ProElement parent,
    ProElemId section_elem_id,
    ProReference sketch_ref,
    ProSelection plane_sel,
    int view_dir,
    int orient_dir,
    ProSelection orient_ref_sel,
    ProElement *section_out);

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

