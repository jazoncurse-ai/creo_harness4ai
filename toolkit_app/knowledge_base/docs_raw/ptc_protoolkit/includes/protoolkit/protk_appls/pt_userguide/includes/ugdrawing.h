
#ifndef UG_DRAWING_H
#define UG_DRAWING_H

#include <ProToolkit.h>
#include <ProDrawing.h>

int UsrDimPoints();
int UsrDrawingCreateDemo();
int UsrListSheets();
int UsrDrawingSolidReplace();
int UsrListViews();
int UsrCreateSheet();
int UsrGroupCreate();
int UsrSurfNoteCreateWrapper();
int UsrBoxSymdefCreateWrapper();
int UsrSymInstCreateWrapper();
int UsrPointTable ();
int UsrLineentityCreateWrapper();

/*Utility Functions*/
ProTextStyle UserCreateTextStyle(wchar_t* font, double height, double width, double slant, double thickness);

#endif
