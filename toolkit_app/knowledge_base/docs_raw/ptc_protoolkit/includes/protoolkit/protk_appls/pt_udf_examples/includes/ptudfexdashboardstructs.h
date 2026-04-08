


#ifndef PTUDFDashboardStructs_h
#define PTUDFDashboardStructs_h

#include <ProToolkit.h>
#include <ProParameter.h>
#include <ProUdf.h>

typedef struct 
{
	ProLine prompt;
	ProType type;
	ProSelection sel_ref;
} PTUDFExReference;

typedef struct
{
	ProLine prompt;
	ProName dim_symbol;
	ProUdfVardimType type;
	double value;
} PTUDFExVarDim;

typedef struct
{
	ProName param_name;
	int owner_id;
	ProType owner_type;
	ProParamvalue value;
} PTUDFExVarParam;

typedef struct
{
	ProPath udf_file_path;
	ProFileName gph_name;
	ProUdfdata udf_data;
	ProName* instance_names;
	ProName instance_name;
	PTUDFExReference* reference_array;
	int num_references;
	PTUDFExVarDim* vardim_array;
	int num_vardims;
	PTUDFExVarParam* varparam_array;
	int num_varparams;
	ProName udf_name;
	ProBoolean udf_name_set;
} PTUDFExUdfdata;

void PTUDFExUpdateReferences (PTUDFExUdfdata* db_udf_data);
void PTUDFExUpdateVarparams (PTUDFExUdfdata* db_udf_data);
void PTUDFExUpdateVardims (PTUDFExUdfdata* db_udf_data);
void PTUDFExUpdateInstances (PTUDFExUdfdata* db_udf_data);

#endif
