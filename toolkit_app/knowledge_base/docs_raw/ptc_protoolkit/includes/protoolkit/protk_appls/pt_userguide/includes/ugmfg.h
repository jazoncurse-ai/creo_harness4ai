

#ifndef UGMFG_H
#define UGMFG_H

#include <ProToolkitErrors.h>
#include <ProSelection.h>
#include <ProElement.h>
#include <ProMfg.h>
#include <ProMdlUnits.h>
#include <ProToolinput.h>

/* ========================================================================= */
/* === Defines ============================================================= */
/* ========================================================================= */

typedef struct elem_table
{
 int	elem_type;
 int	val_type;

} ElemTable;


typedef struct mfg_prm_dbl_value
{
    char        *param_name;
    double      dbl_val;

} MfgPrmDblValue;

typedef struct mfg_prm_str_value
{
    char        *param_name;
    wchar_t     *str_val;

} MfgPrmStrValue;


#define ARRAY            101
#define COMPOUND         102
#define CURVE_COLLECTION 110
#define SURF_COLLECTION  111

/* ========================================================================= */
/* === Utilities =========================================================== */
/* ========================================================================= */
ProError UserHolesetArrSet( ProSelection    *axes,
                            ProElement      holesets_elem );
ProError UserToolSetupSet( ProTool        *tool,
                           int            pocket_num,
                           ProElement     tool_setup_elem );

ProError UserParamToolCreate ( ProMfg          mfg_model,
                               ProToolType     tool_type,
                               wchar_t         *tool_id,
                               MfgPrmDblValue  params[],
                               int             num_params,
                               ProUnitLength   units,
                               ProTool         *tool );

ProError UserMfgWcellAddToolSetup( ProTool      *tool,
                                   int          pocket_num,
                                   ProElement   tool_arr_elem );
ProError UserDrillHolesetArrSet( ProSelection    *axes,
                                 ProElement      holesets_elem );
ProError UserCsinkHolesetArrSet( double		 csink_diam,
                                 ProElement      holesets_elem );
ProError UserNcSeqTreeCommonElementsAdd ( ProMfg             mfg_model,
                                          int                feat_type,
                                          ProNcseqType       ncseq_type,
                                          ProName            feat_name,
                                          ProSelection       operation,
                                          ProSelection       retract_plane,
                                          ProSelection       seq_csys,
                                          ProMfgToolHeadType head_num,
                                          int                pocket_num,
                                          wchar_t            *tool_name,
                                          MfgPrmDblValue     dbl_params[],
                                          int                n_dbl_params,
                                          MfgPrmStrValue     str_params[],
                                          int                n_str_params,
                                          ProElement         elem_tree );

ProBool UserWorkcellTreeToolPocketGet( ProElement         wc_elem_tree,
                                       ProMfgToolHeadType head_num,
                                       ProLine            tool_name,
                                       int                *p_pocket_num );
ProError UserWorkcellToolAdd( ProMfg             mfg_model,
                              ProSelection       workcell,
                              ProMfgToolHeadType head_num,
                              ProToolType        tool_type,
                              ProLine            tool_name,
                              MfgPrmDblValue     params[],
                              int                n_params,
                              ProUnitLength      units,
                              ProBool            allow_reuse_existing,
                              int                *p_pocket_num );

ProError UserTrajToolMtnArrSet( ProSelection    curve,
                                ProElement      tm_arr_elem );
ProError UserManualCycleMtnArrSet( ProElement      tm_arr_elem );
ProError UserMfgParamArrSet( MfgPrmDblValue  dbl_params[],
                             int             n_dbl_params,
                             MfgPrmStrValue  str_params[],
                             int             n_str_params,
                             ProElement      params_elem );
ProError UserMfgModelFeatureCreate ( ProMfg     mfg_model,
                                     ProElement elem_tree,
                                     ProFeature *p_feature );
ProError UserTrajCurveSet( ProSelection    curve_feat,
                           ProElement      traj_curve_elem );

ProError UserMfgOffsetSet( ProBool                 apply_offset,
                           ProMaterialRmvSide      material_side,
                           ProBool                 flip_crv_dir,
                           ProElement              offset_elem );

ProError UserToolFileRead ( ProMfg          mfg_model,
                            wchar_t         *tool_id,
                            ProPath         file_name,
                            ProBool         allow_redefine,
                            ProTool         *p_tool );

#endif
