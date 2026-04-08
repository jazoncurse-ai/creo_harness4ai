

#ifndef PTUDFExamples_h
#define PTUDFExamples_h

#include <ProToolkit.h>
#include <ProParameter.h>

#include <ProUICmd.h> 
#include <ProUdf.h>

#define PT_TEST_LOG(func,result,isErr) ;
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

#ifndef PT_TEST_LOG_NOT_FOUND_OK
#define PT_TEST_LOG_NOT_FOUND_OK(func) \
    PT_TEST_LOG (func, status, status != PRO_TK_NO_ERROR && status != PRO_TK_E_NOT_FOUND)
#endif

ProError status;

ProBoolean show_ui = PRO_B_TRUE;

ProError PTUDFExParamVerify (ProParameter* param, ProParamvalue* value, ProLine reason);
/* 
   Purpose: Check if a given parameter can be assigned a given value,
            based on the parameters enumeration, range, and constraints.

   Input Arguments:
           param - The parameter.
	   value - The value.

   Output Arguments: 
           reason - Descriptive string describing the reason for the failure.

   Return Values:
           PRO_TK_NO_ERROR - The value can be assigned to the parameter.
	   PRO_TK_NOT_VALID - The value cannot be assigned to the parameter.
*/

typedef enum 
{
  PT_UDF_EX_PARAM_INFO_TEXT, /* Text based output of parameter data. */
  PT_UDF_EX_PARAM_INFO_CSV, /* CSV output:
			       Name,mdl,owner_type,owner_id,
			       value_type,value,units,
			       description,designation,enumeration,range,
			       tableset
			    */
  PT_UDF_EX_PARAM_INFO_XML /* XML output (not implemented) */
} PTUDFExParamInfoFormat;

ProError PTUDFExParamInfoWrite (ProModelitem* param_owner,
				PTUDFExParamInfoFormat format,
				ProFileName output_file,
				ProBoolean append,
				ProParameterFilter filter_action,
				ProAppData app_data);
/* 
   Purpose: Write a data file 

   Input Arguments:
           param_owner - The model, feature, or AE that owns the parameters.
	   format - The format of the output file.
	   output_file - The output file name.
	   append - PRO_B_TRUE to append to existing file, PRO_B_FALSE to write
	            a new file.
	   filter_action - A filter action function to pass to
	                   ProParameterVisit.  If NULL, all parameters will
                           be processed.
           app_data - Application data to pass to ProParameterVisit to be used
                      by the filter action.  Can be NULL.

   Output Arguments: 
           none

   Return Values:
           PRO_TK_NO_ERROR - The value can be assigned to the parameter.
	   PRO_TK_E_NOT_FOUND - No parameters were found and processed.
*/


ProError PTUDFExPostLibraryEditAction(ProName name, ProFeature* features);
/* 
   Purpose: Write a data file for all of the AE parameters in the features
            used to construct a UDF.

   Input Arguments:
        name - The UDF name.
        features - ProArray of features included in this UDF.
        <P><B>Note:</B>If the UDF being modified does not
        contain a reference part, this array will be empty.

   Output Arguments: 
        none

   Return Values:
        PRO_TK_NO_ERROR - Created the data file.     
*/

ProError PTUDFExAEConstraintsWrite (ProModelitem* param_owner,
				    ProFileName output_file,
				    ProBoolean append);
/* 
   Purpose: Write a data file containing the table-imposed parameter 
            constraints.

   Input Arguments:
        param_owner - The parameter owner.
        output_file - The file name.
	append - PRO_B_TRUE to append data to this file,
	         PRO_B_FALSE to overwrite it.
 
   Output Arguments: 
        none

   Return Values:
        PRO_TK_NO_ERROR - Created the data file.     
*/

ProError PTUDFExUgroupPreventAction (ProGroup* group);
/* 
   Purpose: This notification prevents the user from ungroup a group.

   Input Arguments:
        group - The group.
 
   Output Arguments: 
        none

   Return Values:
        PRO_TK_GENERAL_ERROR - Prevents the ungroup.
	PRO_TK_NO_ERROR - Allows it (not used in this instance of the 
                          notification).
*/

int PTUDFExUDFDashboardMain ();
/* 
   Purpose: The action function for the UDF placement example.

   Input Arguments:
        none
 
   Output Arguments: 
        none

   Return Values:
        Not used.
*/

uiCmdAccessState PTUDFExAccessPlaceUDF (uiCmdAccessMode access_mode);
/* 
   Purpose: The access function for the UDF placement example.

   Input Arguments:
        access_mode - Whether or not to allow error messages.
 
   Output Arguments: 
        none

   Return Values:
        The access for this command.
*/

int PTUDFExUDFDismissCmd();
/* 
   Purpose: Dismiss cmd for the UDF example dashboard.

   Input Arguments:
        none
 
   Output Arguments: 
        none

   Return Values:
        Not used.
*/

uiCmdAccessState PTUDFExAccessDismissCmd (uiCmdAccessMode access_mode);
/* 
   Purpose: The access function for the UDF example dashboard dismiss cmd.

   Input Arguments:
        access_mode - Whether or not to allow error messages.
 
   Output Arguments: 
        none

   Return Values:
        The access for this command.
*/


	    

#endif
