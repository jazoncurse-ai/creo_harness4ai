

#ifndef UGUTILUI_H
#define UGUTILUI_H

PRO_BEGIN_C_DECLS

ProError UserPromptUI (char* new_title, 
						char* new_label,  
						int max_length, 
						wchar_t** input);
/*
	Purpose: Utility to prompt users to enter a string value.  Uses the resource file
				uguiprompt.res.

	Input Arguments:
		new_title  -   The title for the dialog.  Can be NULL.
		new_label  -   The prompt for the dialog.   Can be NULL.
		max_length -   The maximum number of wide-characters the user may enter.  
							If PRO_VALUE_UNUSED, an unlimited number will be allowed.

	Output Arguments:
		input      -   The user's input string.  Free this string using ProWstringFree.

	Return Values:
		PRO_TK_NO_ERROR - The user entered a string and chose 'OK'.
		PRO_TK_GENERAL_ERROR - The user chose 'Cancel'.
*/

PRO_END_C_DECLS

#endif
