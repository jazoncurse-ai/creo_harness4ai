

/* 
Header for UgCreoSweepCreate.c
*/

#include <ProToolkit.h>
#include <ProTKRunTime.h>
#include <ProMenuBar.h>
#include <ProCollect.h>
#include <ProMessage.h>
#include <ProSweep.h>
#include <ProElemId.h>
#include <ProElement.h>
#include <ProStdSection.h>
#include <ProNotify.h>
#include <ProUIDashboard.h>
#include <ProUILayout.h>
#include <ProUIPushbutton.h>
#include <ProUtil.h>
#include <ProUIDialog.h>
#include <ProUtil.h>
#include <ProUIRadiogroup.h>
#include <ProUICheckbutton.h>
#include <ProUIOptionmenu.h>
#include <ProCrvcollection.h>
#include <ProSolid.h>
#include <ProUIList.h>
#include <ProUIInputpanel.h>
#include <ProSelbuffer.h>
#include <ProSelection.h>
#include <ProReference.h>
#include <ProModelitem.h>
#include <ProDirection.h>


/* Dashboard related declarations START */
ProError UgSweepStdDashboardPageNotification (ProUIDashboardPage page, ProUIDashboardPageEventType event_type,ProAppData appdata);

typedef ProError (*UgSweepAppDashboardPageSetupProcedure) (ProName dashboard_name, int page_no, ProAppData appdata, ProUIDashboardPageOptions* p_options);

ProError UgSweepAppSetupAllPagesFromFile (ProName dashboard_name,int page_no, ProAppData appdata,ProUIDashboardPageOptions* p_options);

ProError UgSweepDashboardMainPageSetup (ProUIDashboardPage page,ProUIDashboardEventType event_type,ProAppData appdata);

ProError UgSweepAppPageWriteAction (ProUIDashboardPage page,ProUIDashboardPageEventType event_type,ProAppData appdata);

ProError UgSweepAppDashboardOptionsSetup (ProName dashboard_name,int num_slideup_panels,UgSweepAppDashboardPageSetupProcedure procedure, 
	                                         ProAppData app_data,ProUIDashboardShowOptions* p_options);

ProError UgSweepAppDashboardSlideupPageSetup (ProUIDashboardPage page,ProUIDashboardEventType event_type,ProAppData appdata);

ProError UgSweepAppDashboardOptionPageSetup (ProUIDashboardPage page,ProUIDashboardEventType event_type,ProAppData appdata);

ProError UgSweepAppAddRectangle (ProSection nsketch,int offset);

ProError UgSweepAppAddCircle (ProSection nsketch);

ProError UgSweepAppAddEllipse (ProSection nsketch);

typedef struct page_data_t
{
  ProUIDashboardpageCallbackFunction action;
  ProUIDashboardpageCallbackFunction create_action;
} UgSweepAppDashboardPageData;


/* Action function callbacks */
void Select_SldorSrf_CB (char *dialog, char *component,ProAppData  appData);
void Activate_RemoveMat_CB (char *dialog, char  *component, ProAppData  appData);
void Activate_ThinFeat_CB (char *dialog, char *component, ProAppData  appData);
void Activate_DONE_CB (char *dialog, char *component,ProAppData  appData);
void Activate_Cancel_CB (char *dialog, char *component, ProAppData  appData);
void Activate_PushButton3_CB (char *dialog,char *component,ProAppData  appData);
void Select_PRO_E_FRM_NORMAL_CB (char *dialog,char *component,ProAppData  appData);
void Activate_InputPanel1_CB (char *dialog,char *component, ProAppData  appData);
void Activate_CheckButton1_CB (char *dialog,char *component,ProAppData  appData);
void Activate_DirElemList_CB (char *dialog,char  *component, ProAppData  appData);
void Activate_PBRemove_CB (char *dialog,char*component,ProAppData  appData);
void EnableDonebutton(ProUIDashboardPage*);
ProError UgSweepAppDashCallbackNotify(ProUIDashboard dashboard,ProUIDashboardEventType type,ProAppData data);

/* Element tree related declarations */
ProError UgSweepAppBuildElementTree();

typedef struct elemtreeValues
{  
  int PRO_E_FRM_NORMAL_value;
  int PRO_E_EXT_SURF_CUT_SOLID_TYPE_value;
  int PRO_E_REMOVE_MATERIAL_value;
  int PRO_E_FEAT_FORM_IS_THIN_value;
  int PRO_E_END_SRF_ATTR_value;
  ProCollection PRO_E_FRM_OPT_TRAJ_crvColl;
  ProReference PRO_E_DIRECTION_REFERENCE_value;
  char PRO_E_STD_FEATURE_NAME_value[PRO_NAME_SIZE];
  ProUIDashboard sweepDashboard;
  int curvesCollected;
  int dirReferselected;
  int PRO_E_FRM_USER_X_value;
  ProSelection PRO_E_FRM_START_X_dirValue;
}OtkSweepElemtreeValues;


