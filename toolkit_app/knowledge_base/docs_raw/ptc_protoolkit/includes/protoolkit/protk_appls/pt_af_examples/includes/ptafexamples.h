
#ifndef PTAFExamples_h
#define PTAFExamples_h

#include <ProToolkit.h>
#include <ProMenuBar.h>
#include <ProFeatType.h>
#include <ProElement.h>

#define PTAFEX_PRO_FEAT_ROUND PRO_FEAT_ROUND
#define PTAFEX_PRO_FEAT_DRAFT PRO_FEAT_DRAFT
#define PTAFEX_PRO_FEAT_CHAMFER PRO_FEAT_CHAMFER
#define PTAFEX_PRO_FEAT_NONE PRO_VALUE_UNUSED

#ifndef PT_TEST_LOG
#define PT_TEST_LOG(func,result,isErr) \
if (isErr) \
    printf ("Error: %s \t%d\n", func, result); \
else \
    printf ("LOG: %s \t%d\n", func, result);
#endif


#ifndef PT_TEST_LOG_SUCC
#define PT_TEST_LOG_SUCC(func) \
    PT_TEST_LOG (func, status, status != PRO_TK_NO_ERROR)
#endif

ProError status;
ProMdl		 curr_mdl;

ProFileName  message_file_init;

uiCmdAccessState TestPTAFExCreateRoundFeatureAccess(uiCmdAccessMode);
ProError PTAFExCreateRoundfromAE(void);

uiCmdAccessState TestPTAFExCreateChamferFeatureAccess(uiCmdAccessMode);
ProError PTAFExCreateChamferfromAE(void);

uiCmdAccessState TestPTAFExCreateDraftFeatureAccess(uiCmdAccessMode);
ProError PTAFExCreateDraftfromAE(void);

uiCmdAccessState TestPTAFExUpdatePatternNotes(uiCmdAccessMode);
ProError PTAFExUpdateNotePattern(void);

uiCmdAccessState PTTestAccessNotesSelected(uiCmdAccessMode);
int PTNoteConvert ();

uiCmdAccessState PTTestAccessInfoMfgTemplate(uiCmdAccessMode);
int PTMfgTemplateAEWriteBOM ();

ProError PTAFExGetAEFromSelectionbuffer(ProAnnotationElem *);
ProError PTAFExGetFeatureType(ProAnnotationElem *, int *);
ProError PTAFExAEParameterVisitAction (ProParameter *, ProError, ProAppData);
ProError PTAFExGetFeatureValue(ProAnnotationElem *annot_elem, double *value);
ProError PTAFExTestforSelectionsInBuffer ();

ProError PTTestFeatureCreate_low ( ProMdl , ProElement); 
ProBoolean PTAFSurfaceIsDatum (ProGeomitem*);

#endif
