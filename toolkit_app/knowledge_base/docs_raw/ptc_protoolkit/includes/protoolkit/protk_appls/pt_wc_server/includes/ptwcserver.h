
#ifndef PTWCServer_h
#define PTWCServer_h

#include <ProToolkit.h>
#include <ProMenuBar.h>
#include <ProFeatType.h>
#include <ProElement.h>
#include <ProWTUtils.h>

FILE* errlog_fp;

#define PT_TEST_LOG_INIT errlog_fp = fopen ("pt_wc_server.log", "w");

#define PT_TEST_LOG_CLOSE fclose (errlog_fp);

#ifndef PT_TEST_LOG
#define PT_TEST_LOG(func,result,isErr) \
if (isErr) \
{\
	printf ("Error: %s \t%d\n", func, result); \
    fprintf (errlog_fp, "Error: %s \t%d\n", func, result); \
}\
else \
{\
	printf ("LOG: %s \t%d\n", func, result); \
    fprintf (errlog_fp, "LOG: %s \t%d\n", func, result); \
}
#endif


#ifndef PT_TEST_LOG_SUCC
#define PT_TEST_LOG_SUCC(func) \
    PT_TEST_LOG (func, status, status != PRO_TK_NO_ERROR)
#endif

ProError status;
ProFileName  message_file_init;

typedef struct
{
	wchar_t* username;             /* Username to use in 
										authentication to this server. */
	wchar_t* password;             /* Password to use in
										authentication to this server.  
										IMPORTANT: This technique is used 
										for flexibility and not recommended 
										for secure passwords. */
	wchar_t* server_url;			/* Server URL for the projectlink server,
										e.g. http://pds.ptc.com/Windchill */
	wchar_t* project;				/* Project name.  */
	wchar_t** design_models;		/* Full paths to design models (parts and/or
										assemblies) */
	wchar_t** plan_models;			/* Full paths to plan models (drawings) */
} PTWCInitFileInfo;

/*--------------------------------------------------------------------*\
	Defines for the item indicators in the registry file.
\*--------------------------------------------------------------------*/
#define REG_FILE_USERNAME "username"
#define REG_FILE_PASSWORD "password"
#define REG_FILE_SERVER_URL "server_url"
#define REG_FILE_PROJECT "project"
#define REG_FILE_DESIGN_MODEL "design_model"
#define REG_FILE_PLAN_MODEL "plan_model"


extern ProError PTWCGetInitFileInfo (char* file, PTWCInitFileInfo* info);
extern void PTWCInitFileDataFree (PTWCInitFileInfo* info);

extern ProError PTWCUtilSetInteractive (ProBoolean interactive);
extern void PTWCUtilWstringToLower (wchar_t* str);
extern ProError PTWCUtilConflictReport (ProServerConflicts conflicts);
extern ProError PTWCUtilCheckinWSToFolder (wchar_t* ws_name, wchar_t* folder);
extern ProError PTWCUtilBuildPJLFolder (wchar_t* server, wchar_t* project, 
										char* foldername, ProPath folder);
extern ProError PTWCUtilBuildServerFolder (wchar_t* server, wchar_t* folderpath,
											ProPath folder);
extern ProError PTWCUtilCheckinWSToFolder (wchar_t* ws_name, ProPath folder);
extern ProError PTWCUtilBuildWSPath (wchar_t* server, wchar_t* ws_name,
							  ProPath folder);
extern uiCmdAccessState PTWCUtilAccessIfWCServer ();
extern ProError PTWCRemoveAllFromWS (wchar_t* alias, wchar_t* ws_name);

extern int PTWCPopulateServer (char* init_file);

extern int PTWCCreateOrUpdateDXF ();
extern uiCmdAccessState PTWCAccessCreateOrUpdateDXF (uiCmdAccessMode m);

extern int PTWCPartsToProductView();
extern uiCmdAccessState PTWCAccessPartToPView (uiCmdAccessMode m);

extern int PTWCAddInstance();
extern uiCmdAccessState PTWCAccessAddInstance (uiCmdAccessMode m);

#endif
