

 /*
 Header for annotationElemArrayReferencesSet.c
 */

 /*---------------------- Pro/Toolkit Includes ------------------------*/
#include <ProToolkitErrors.h>
#include <ProAnnotationElem.h>


ProError CreoTkSurfaceCollectionReferenceAdd(ProReference* srf_ref_array, ProAnnotationReference* annotation_reference_surf);

ProError CreoTkSurfaceCollectionReferenceAddAllPartSurfaces(ProReference ref_Part, ProAnnotationReference* annotation_reference_surf);

ProError CreoTkCurveCollectionReferenceAdd(ProReference* crv_ref_array, ProAnnotationReference* annotation_reference_curve);

ProError CreoTkAnnotElemArrayReferencesSet();
