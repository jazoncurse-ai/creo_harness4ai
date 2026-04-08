



#ifndef PTMECHEXAMPLES_H
#define PTMECHEXAMPLES_H 

/*--------------------------------------------------------------------*\
  Pro/Toolkit includes -- include this first
\*--------------------------------------------------------------------*/
#include <ProMdl.h>
#include <ProGeomitemdata.h>
#include <ProMechItem.h>
#include <ProMechanica.h>
#include <ProMechConstraint.h>
#include <ProMechLoad.h>
#include <ProMechMaterialOrient.h>
#include <ProMechMass.h>
#include <ProMechValue.h>
#include <ProModelitem.h>

/*--------------------------------------------------------------------*\
  Macro to report a call to a toolkit function.
\*--------------------------------------------------------------------*/
#define PT_TEST_LOG(func,status,err) \
 if (err) \
  { \
    printf (" LOG Error: %s\t%d\n", func, status); \
  } \
 else \
   printf (" LOG %s\t%d\n", func, status);

#define PT_TEST_LOG_SUCC(func) \
PT_TEST_LOG (func, status, status != PRO_TK_NO_ERROR)

/*--------------------------------------------------------------------*\
  Application data types 
\*--------------------------------------------------------------------*/

typedef struct
{
  ProMechDisplacementConstrType type;
  ProMechExpression value_expr;
}
PTMechExConstraintdata; 

typedef struct
{
  ProMechGeomrefType type;
  ProMechGeomrefSubType subtype;
  int id;
  ProAsmcomppath *path;
} PTMechExGeomRef;


typedef struct {
	int item_id;
	wchar_t *item_name;

}mechItemNameData;

typedef struct {
	char *item_name;
	ProMechItem *item;

}mechItemData;

/*--------------------------------------------------------------------*\
Function prototypes
\*--------------------------------------------------------------------*/

extern ProError PTMechExDelete();
extern ProError PTMechExMagChange(); 
extern ProError PTMechExConstrCopy(); 
extern ProError PTMechExMatOrient();
extern ProError PTMechExLoadOper();
extern ProError PTMechExStructLoadOper();
extern ProError PTMechExThermLoadOper();
extern ProError PTMechExForceLoad();
extern ProError PTMechExPressureLoad();
extern ProError PTMechExBearingLoad();
extern ProError PTMechExGravityLoad();
extern ProError PTMechExCentrifLoad();
extern ProError PTMechExStructtempLoad();
extern ProError PTMechExHeatLoad();
extern ProError PTMechExDeleteAndPop();

extern ProError PTMechExGeomReferenceCreate (PTMechExGeomRef* reference ,
					    ProMechGeomref *geom_ref);

extern ProError PTMechExGetMechItemNameById (ProSolid solid, ProType type,
				         int item_id, ProName mechitem_proname);

extern ProError PTMechExConstraintsetNameGet (ProMechItem *item,
					      ProCharLine file_name);

extern ProError PTMechExGetMechItemByName (ProSolid solid, ProType type,
					   char* item_name, ProMechItem *item);

extern ProError PTMechExMagValueIncrease(ProLine input_val,
				         ProLine output_val);

extern ProError PTMechExConstraintAddinConstraintset (ProMdl part,
						      char *constrset_name,
                                                      ProMechItem *constraint);

extern ProError PTMechExGeomReferenceArrayCreate (int num_ents,
						 PTMechExGeomRef* array_refs,
						 ProMechGeomref **geom_refs);

extern  ProError MechItem_ActionFn_id (ProMechItem* item,
				       ProError filter_status,
                                       ProAppData app_data);

extern  ProError MechItem_ActionFn_name (ProMechItem* item,
					 ProError filter_status,
                                         ProAppData app_data);

extern ProError PTMechExComponentsVectoredValueCreate (int n_vector, 
						       ProMechExpression exp[], 
						       ProMechVectoredValue *vector_val);

extern ProError PTMechExAddLoadinLoadset (ProMdl mdl, 
					  char* name, 
					  ProMechItem *m_item);

extern ProError PTMechExValueByExpressionCreate (ProMechExpression exp, 
						 ProMechValue *m_value);

extern ProError PTMechExDirVectorMagnitudeValueCreate (int data, 
						       ProMechExpression mech_exp[], 
						       ProMechExpression expr, 
						       ProMechVectoredValue *vector);

extern ProError PTMechExLoadsetCreate (ProSolid model, 
				       char* loadset_name);

extern ProError PTMechExItemProcess (ProMdl model, 
				      ProError status, 
                                      ProMechItem item); 
                                      
extern ProError PTMechExReferencesSet (ProMdl mdl, 
					char* load_name, 
                                        ProMechItem *item);

#endif /* PTMECHEXAMPLES_H */


