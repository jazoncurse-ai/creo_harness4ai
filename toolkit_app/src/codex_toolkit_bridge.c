#include <ProToolkit.h>
#include <windows.h>
#include <ProMdl.h>
#include <ProElement.h>
#include <ProElempath.h>
#include <ProDtmCrv.h>
#include <ProDtmAxis.h>
#include <ProExtrude.h>
#include <ProRevolve.h>
#include <ProSweep.h>
#include <ProFeatType.h>
#include <ProFeature.h>
#include <ProGeomitem.h>
#include <ProHole.h>
#include <ProMenuBar.h>
#include <ProMessage.h>
#include <ProModelitem.h>
#include <ProUI.h>
#include <ProUIDialog.h>
#include <ProUIInputpanel.h>
#include <ProUILabel.h>
#include <ProUIPushbutton.h>
#include <ProReference.h>
#include <ProSecerror.h>
#include <ProSelection.h>
#include <ProSection.h>
#include <ProSolid.h>
#include <ProStdSection.h>
#include <ProRound.h>
#include <ProChamfer.h>
#include <ProCrvcollection.h>
#include <ProCollect.h>
#include <ProUICmd.h>
#include <ProWindows.h>
#include <ProSurface.h>
#include <ProSurfacedata.h>
#include <ProSolidBody.h>
#include <Pro2dEntdef.h>
#include <ProValue.h>
#include <ProDimension.h>
#include <math.h>
#include <protoolkit/protk_appls/includes/UtilString.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <io.h>
#include <ProArray.h>

/*
 * Minimal synchronous Pro/TOOLKIT app entry points.
 * Build this as a DLL and load it through protk.dat.
 */

static void CodexShowMessage(const wchar_t *message)
{
    ProMessageDisplay(L"codex_msgs.txt", "CODX %0w", message);
}

static uiCmdAccessState CodexAccessDefault(uiCmdAccessMode access_mode)
{
    return ACCESS_AVAILABLE;
}

static const char *CODEX_QUEUE_FILE = "D:\\PTC\\CodexToolkitBridge\\queue\\pending_job.txt";
static const char *CODEX_ACTIONS_FILE = "D:\\PTC\\CodexToolkitBridge\\queue\\pending_actions.txt";
static const char *CODEX_LAST_DEBUG_FILE = "D:\\PTC\\CodexToolkitBridge\\queue\\last_run_debug.txt";
static const char *CODEX_MODEL_ANALYSIS_FILE = "D:\\PTC\\CodexToolkitBridge\\queue\\current_model_analysis.txt";
static const char *CODEX_MODEL_LEARNING_FILE = "D:\\PTC\\CodexToolkitBridge\\queue\\current_model_learning.txt";
static const char *CODEX_MODEL_REBUILD_FILE = "D:\\PTC\\CodexToolkitBridge\\queue\\current_model_rebuild_signature.txt";
static const char *CODEX_MODEL_DETAIL_FILE = "D:\\PTC\\CodexToolkitBridge\\queue\\current_model_detail.txt";
static const char *CODEX_HELICAL_SWEEP_DETAIL_FILE = "D:\\PTC\\CodexToolkitBridge\\queue\\model-ref\\current_helical_sweep_detail.txt";
static const char *CODEX_MODEL_EDGES_SORTED_Y_FILE = "D:\\PTC\\CodexToolkitBridge\\queue\\current_model_edges_sorted_by_y.txt";
static const char *CODEX_MODEL_DETAIL_DIR = "D:\\PTC\\CodexToolkitBridge\\queue\\model_detail";
static const char *CODEX_REBUILD_ACTIONS_FILE = "D:\\PTC\\CodexToolkitBridge\\queue\\pending_actions_rebuild.txt";
static const char *CODEX_REBUILD_GRAPH_FILE = "D:\\PTC\\CodexToolkitBridge\\queue\\pending_actions_rebuild_graph.txt";
static const wchar_t *CODEX_PART_TEMPLATE = L"D:\\PTC\\Creo10M050\\Creo 10.0.5.0\\Common Files\\creo_standards\\templates\\solid_start_part_mmks.prt";
static const wchar_t *CODEX_POWERSHELL = L"C:\\Windows\\System32\\WindowsPowerShell\\v1.0\\powershell.exe";
static const wchar_t *CODEX_PROMPT_SCRIPT = L"run_creo_prompt.ps1";
static const wchar_t *CODEX_SERVER_SCRIPT = L"run_creo_copilot_server.ps1";
static const char *CODEX_PROMPT_DIALOG = "uitools_prompt_dlg";
static const char *CODEX_PROMPT_INPUT_PANEL = "InputPanel_prompt";
static const char *CODEX_PROMPT_TITLE_LABEL = "Label_prompt";
static const char *CODEX_PROMPT_MESSAGE_LABEL = "Message_prompt";
static const char *CODEX_PROMPT_OK = "CommitOK";
static const char *CODEX_PROMPT_CANCEL = "CommitCancel";
static const char *CODEX_PROMPT_QUEUE_FILE = "D:\\PTC\\CodexToolkitBridge\\queue\\pending_prompt.txt";
static const char *CodexErrorLabel(ProError status);
static void CodexLogSectionErrors(const char *stage_prefix, const char *phase, ProWSecerror sec_errors);
static const char *CodexFeatureTypeLabel(ProFeattype type);
static int CodexActionHasValue(const char *value);
static double CodexActionToDouble(const char *value);
static int CodexActionToInt(const char *value);
static ProError CodexMapNamedDatumReferenceToCsysAxis(
    const char *reference_name,
    int *axis_type,
    char *debug_log,
    size_t debug_log_size);
static void CodexAppendFeatureFailureSummary(
    char *summary,
    size_t summary_size,
    const char *prefix,
    ProError status,
    const ProErrorlist *errors,
    const char *debug_text);
static int CodexParseCutDirectionValue(const char *value, int default_value);
static int CodexParseCutMaterialSideValue(const char *value, int default_value);
static void CodexChooseDefaultCutSide(
    const char *reference_name,
    double offset_value,
    int *std_direction_out,
    int *material_side_out);
static void CodexFormatUniqueFeatureName(
    const wchar_t *base_name,
    int instance_id,
    wchar_t *out_name,
    size_t out_count);

static ProError CodexElementInt(ProElemId elem_id, int value, ProElement *element)
{
    ProError status = ProElementAlloc(elem_id, element);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    return ProElementIntegerSet(*element, value);
}

static ProError CodexElementDouble(ProElemId elem_id, double value, ProElement *element)
{
    ProError status = ProElementAlloc(elem_id, element);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    return ProElementDoubleSet(*element, value);
}

static ProError CodexElementPointer(ProElemId elem_id, ProAppData value, ProElement *element)
{
    ProError status = ProElementAlloc(elem_id, element);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    return ProElementSpecialvalueSet(*element, value);
}

static ProError CodexElementSelection(ProElemId elem_id, ProSelection selection, ProElement *element)
{
    ProError status;
    ProValue value = NULL;
    ProValueData value_data;

    status = ProElementAlloc(elem_id, element);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProValueAlloc(&value);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    memset(&value_data, 0, sizeof(value_data));
    value_data.type = PRO_VALUE_TYPE_SELECTION;
    value_data.v.r = selection;

    status = ProValueDataSet(value, &value_data);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProElementValueSet(*element, value);
    }

    ProValueFree(value);
    return status;
}

static ProError CodexElemtreeValueElementAdd(
    ProElement parent,
    ProElemId elem_id,
    ProValueDataType value_type,
    ProAppData value_ptr)
{
    ProError status;
    ProElement element = NULL;
    ProValue value = NULL;
    ProValueData value_data;

    status = ProElementAlloc(elem_id, &element);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    memset(&value_data, 0, sizeof(value_data));

    if (value_type == PRO_VALUE_TYPE_INT)
    {
        status = ProElementIntegerSet(element, *(int *)value_ptr);
    }
    else if (value_type == PRO_VALUE_TYPE_DOUBLE)
    {
        status = ProElementDoubleSet(element, *(double *)value_ptr);
    }
    else if (value_type == PRO_VALUE_TYPE_SELECTION)
    {
        status = ProValueAlloc(&value);
        if (status == PRO_TK_NO_ERROR)
        {
            value_data.type = PRO_VALUE_TYPE_SELECTION;
            value_data.v.r = (ProSelection)value_ptr;
            status = ProValueDataSet(value, &value_data);
        }
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProElementValueSet(element, value);
        }
    }
    else
    {
        status = PRO_TK_BAD_INPUTS;
    }

    if (value != NULL)
    {
        ProValueFree(value);
    }

    if (status == PRO_TK_NO_ERROR)
    {
        status = ProElemtreeElementAdd(parent, NULL, element);
    }

    return status;
}

static ProError CodexElementReference(ProElemId elem_id, ProSelection selection, ProElement *element)
{
    ProError status;
    ProReference reference = NULL;

    status = ProElementAlloc(elem_id, element);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSelectionToReference(selection, &reference);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProElementReferenceSet(*element, reference);
    return status;
}

static void CodexFormatUniqueFeatureName(
    const wchar_t *base_name,
    int instance_id,
    wchar_t *out_name,
    size_t out_count)
{
    if (out_name == NULL || out_count == 0)
    {
        return;
    }

    if (base_name == NULL || base_name[0] == L'\0')
    {
        out_name[0] = L'\0';
        return;
    }

    if (instance_id <= 0)
    {
        wcsncpy(out_name, base_name, out_count - 1);
        out_name[out_count - 1] = L'\0';
        return;
    }

    swprintf(out_name, out_count, L"%ls_%d", base_name, instance_id);
}

static int CodexParseCutDirectionValue(const char *value, int default_value)
{
    if (value == NULL || value[0] == '\0')
    {
        return default_value;
    }
    if (_stricmp(value, "side_one") == 0 || _stricmp(value, "one") == 0 || strcmp(value, "1") == 0)
    {
        return PRO_EXT_CR_IN_SIDE_ONE;
    }
    if (_stricmp(value, "side_two") == 0 || _stricmp(value, "two") == 0 || strcmp(value, "2") == 0)
    {
        return PRO_EXT_CR_IN_SIDE_TWO;
    }
    return default_value;
}

static int CodexParseCutMaterialSideValue(const char *value, int default_value)
{
    if (value == NULL || value[0] == '\0')
    {
        return default_value;
    }
    if (_stricmp(value, "side_one") == 0 || _stricmp(value, "one") == 0 || strcmp(value, "1") == 0)
    {
        return PRO_EXT_MATERIAL_SIDE_ONE;
    }
    if (_stricmp(value, "side_two") == 0 || _stricmp(value, "two") == 0 || strcmp(value, "2") == 0)
    {
        return PRO_EXT_MATERIAL_SIDE_TWO;
    }
    return default_value;
}

static void CodexChooseDefaultCutSide(
    const char *reference_name,
    double offset_value,
    int *std_direction_out,
    int *material_side_out)
{
    int direction = PRO_EXT_CR_IN_SIDE_TWO;
    int material_side = PRO_EXT_MATERIAL_SIDE_TWO;

    if (reference_name != NULL && reference_name[0] != '\0')
    {
        if (_stricmp(reference_name, "FRONT") == 0 ||
            _stricmp(reference_name, "RIGHT") == 0 ||
            _stricmp(reference_name, "TOP") == 0)
        {
            if (offset_value > 0.0)
            {
                direction = PRO_EXT_CR_IN_SIDE_ONE;
            }
            else
            {
                direction = PRO_EXT_CR_IN_SIDE_TWO;
            }
        }
    }

    /*
     * Keep the cut-region default tied to the interior of the closed sketch.
     * Official cut samples treat PRO_E_STD_MATRLSIDE separately from depth
     * direction, so callers may still override it explicitly in the queue.
     */
    material_side = PRO_EXT_MATERIAL_SIDE_TWO;

    if (std_direction_out != NULL)
    {
        *std_direction_out = direction;
    }
    if (material_side_out != NULL)
    {
        *material_side_out = material_side;
    }
}

static const wchar_t *CodexChooseProjectedFallbackPlane(
    const wchar_t *place_plane_name,
    const wchar_t *orient_plane_name);

static ProError CodexProjectSecondaryReferencePlane(
    ProSolid solid,
    ProSection section,
    const wchar_t *place_plane_name,
    const wchar_t *orient_plane_name,
    int *projected_ref_id);

typedef struct CodexElemTreeData
{
    int level;
    int elem_id;
    ProValueData data;
} CodexElemTreeData;

static ProError CodexOfficialElemtreeCreate(
    CodexElemTreeData *elemarr,
    int n_elem,
    ProElement base_tree,
    ProElement *elem_tree)
{
    ProElement elem_level[10];
    ProElement elem = NULL;
    ProError status = PRO_TK_NO_ERROR;
    int i;

    if (elemarr == NULL || n_elem <= 0 || elem_tree == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    memset(elem_level, 0, sizeof(elem_level));
    if (base_tree != NULL)
    {
        elem_level[0] = base_tree;
    }

    for (i = 0; i < n_elem; ++i)
    {
        elem = NULL;
        status = ProElementAlloc((ProElemId)elemarr[i].elem_id, &elem);
        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }

        if (elemarr[i].data.type != (ProValueDataType)-1)
        {
            switch (elemarr[i].data.type)
            {
            case PRO_VALUE_TYPE_INT:
                status = ProElementIntegerSet(elem, elemarr[i].data.v.i);
                break;
            case PRO_VALUE_TYPE_DOUBLE:
                status = ProElementDoubleSet(elem, elemarr[i].data.v.d);
                break;
            case PRO_VALUE_TYPE_POINTER:
                status = ProElementSpecialvalueSet(elem, (ProAppData *)elemarr[i].data.v.p);
                break;
            case PRO_VALUE_TYPE_STRING:
                status = ProElementStringSet(elem, (char *)elemarr[i].data.v.s);
                break;
            case PRO_VALUE_TYPE_WSTRING:
                status = ProElementWstringSet(elem, (wchar_t *)elemarr[i].data.v.w);
                break;
            case PRO_VALUE_TYPE_SELECTION:
            {
                ProReference ref_1 = NULL;
                status = ProSelectionToReference(elemarr[i].data.v.r, &ref_1);
                if (status == PRO_TK_NO_ERROR)
                {
                    status = ProElementReferenceSet(elem, ref_1);
                }
                break;
            }
            case PRO_VALUE_TYPE_TRANSFORM:
                status = ProElementTransformSet(elem, (double (*)[4])elemarr[i].data.v.t);
                break;
            case PRO_VALUE_TYPE_BOOLEAN:
                status = ProElementBooleanSet(elem, elemarr[i].data.v.b);
                break;
            default:
                status = PRO_TK_BAD_INPUTS;
                break;
            }
            if (status != PRO_TK_NO_ERROR)
            {
                return status;
            }
        }

        if (elemarr[i].level != 0)
        {
            status = ProElemtreeElementAdd(elem_level[elemarr[i].level - 1], NULL, elem);
            if (status != PRO_TK_NO_ERROR)
            {
                return status;
            }
        }

        elem_level[elemarr[i].level] = elem;
    }

    *elem_tree = elem_level[0];
    return PRO_TK_NO_ERROR;
}

static ProError CodexOfficialElemtreeElementGet(
    ProElement elem_tree,
    ProElempathItem *elempath_data,
    int path_size,
    ProElement *p_element)
{
    ProElempath path = NULL;
    ProError status;

    status = ProElempathAlloc(&path);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProElempathDataSet(path, elempath_data, path_size);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProElemtreeElementGet(elem_tree, path, p_element);
    }

    ProElempathFree(&path);
    return status;
}

static ProError CodexSetChildren(ProElement parent, ProElement *children, int count)
{
    return ProElementChildrenSet(parent, NULL, children, count);
}

static ProError CodexAddElementByPath(
    ProElement root,
    ProElempathItem *path_items,
    int path_count,
    ProElement child)
{
    ProError status;
    ProElempath path = NULL;

    status = ProElempathAlloc(&path);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProElempathDataSet(path, path_items, path_count);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProElemtreeElementAdd(root, path, child);
    }

    ProElempathFree(&path);
    return status;
}

static void CodexAppendText(char *target, size_t target_size, const char *text)
{
    size_t current_len;
    size_t append_len;

    if (target == NULL || target_size == 0 || text == NULL || text[0] == '\0')
    {
        return;
    }

    current_len = strnlen(target, target_size);
    if (current_len >= target_size - 1)
    {
        target[target_size - 1] = '\0';
        return;
    }

    append_len = strnlen(text, target_size - 1 - current_len);
    memcpy(target + current_len, text, append_len);
    target[current_len + append_len] = '\0';
}

static void CodexWriteDebugFile(const char *text)
{
    FILE *file = fopen(CODEX_LAST_DEBUG_FILE, "w");

    if (file == NULL)
    {
        return;
    }

    if (text != NULL)
    {
        fputs(text, file);
        fputc('\n', file);
    }

    fclose(file);
}

static void CodexResetDebugFile(const char *header)
{
    FILE *file = fopen(CODEX_LAST_DEBUG_FILE, "w");

    if (file == NULL)
    {
        return;
    }

    if (header != NULL && header[0] != '\0')
    {
        fputs(header, file);
        fputc('\n', file);
    }

    fflush(file);
    _commit(_fileno(file));
    fclose(file);
}

static void CodexAppendDebugFile(const char *text)
{
    FILE *file = fopen(CODEX_LAST_DEBUG_FILE, "a");

    if (file == NULL)
    {
        return;
    }

    if (text != NULL && text[0] != '\0')
    {
        fputs(text, file);
        fputc('\n', file);
    }

    fflush(file);
    _commit(_fileno(file));
    fclose(file);
}

static void CodexCheckpointDebug(const char *stage_log)
{
    if (stage_log == NULL || stage_log[0] == '\0')
    {
        return;
    }

    CodexAppendDebugFile(stage_log);
}

static ProError CodexLaunchProcess(const wchar_t *command_line, const wchar_t *working_directory)
{
    STARTUPINFOW startup_info;
    PROCESS_INFORMATION process_info;
    wchar_t mutable_command[1024];
    BOOL launched;

    if (command_line == NULL || command_line[0] == L'\0')
    {
        return PRO_TK_BAD_INPUTS;
    }

    wcsncpy(mutable_command, command_line, sizeof(mutable_command) / sizeof(mutable_command[0]) - 1);
    mutable_command[sizeof(mutable_command) / sizeof(mutable_command[0]) - 1] = L'\0';

    ZeroMemory(&startup_info, sizeof(startup_info));
    startup_info.cb = sizeof(startup_info);
    ZeroMemory(&process_info, sizeof(process_info));

    launched = CreateProcessW(
        NULL,
        mutable_command,
        NULL,
        NULL,
        FALSE,
        CREATE_NO_WINDOW,
        NULL,
        working_directory,
        &startup_info,
        &process_info);

    if (!launched)
    {
        wchar_t message[PRO_LINE_SIZE];
        DWORD error = GetLastError();
        swprintf(message, PRO_LINE_SIZE, L"Failed to launch helper process (winerr=%lu).", (unsigned long)error);
        CodexShowMessage(message);
        return PRO_TK_GENERAL_ERROR;
    }

    CloseHandle(process_info.hThread);
    CloseHandle(process_info.hProcess);
    return PRO_TK_NO_ERROR;
}

static ProError CodexGetWorkspaceRoot(wchar_t *buffer, size_t buffer_size)
{
    DWORD length;
    wchar_t user_profile[MAX_PATH];

    if (buffer == NULL || buffer_size == 0)
    {
        return PRO_TK_BAD_INPUTS;
    }

    buffer[0] = L'\0';
    length = GetEnvironmentVariableW(L"USERPROFILE", user_profile, MAX_PATH);
    if (length == 0 || length >= MAX_PATH)
    {
        return PRO_TK_GENERAL_ERROR;
    }

    swprintf(
        buffer,
        buffer_size,
        L"%ls\\Documents\\Playground",
        user_profile);
    return PRO_TK_NO_ERROR;
}

static ProError CodexLaunchPowerShellScript(const wchar_t *script_name)
{
    wchar_t command_line[2048];
    wchar_t script_path[1024];
    wchar_t workspace_root[512];
    ProError status;

    if (script_name == NULL || script_name[0] == L'\0')
    {
        return PRO_TK_BAD_INPUTS;
    }

    status = CodexGetWorkspaceRoot(workspace_root, sizeof(workspace_root) / sizeof(workspace_root[0]));
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    swprintf(
        script_path,
        sizeof(script_path) / sizeof(script_path[0]),
        L"%ls\\%ls",
        workspace_root,
        script_name);

    swprintf(
        command_line,
        sizeof(command_line) / sizeof(command_line[0]),
        L"\"%ls\" -NoProfile -ExecutionPolicy Bypass -File \"%ls\"",
        CODEX_POWERSHELL,
        script_path);

    return CodexLaunchProcess(command_line, workspace_root);
}

typedef struct
{
    wchar_t **input;
    int limit;
} CodexPromptData;

static ProError CodexWritePromptFile(const wchar_t *prompt)
{
    FILE *file = NULL;
    int utf8_len;
    int written;
    char *utf8 = NULL;

    if (prompt == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    utf8_len = WideCharToMultiByte(CP_UTF8, 0, prompt, -1, NULL, 0, NULL, NULL);
    if (utf8_len <= 0)
    {
        return PRO_TK_GENERAL_ERROR;
    }

    utf8 = (char *)calloc((size_t)utf8_len, sizeof(char));
    if (utf8 == NULL)
    {
        return PRO_TK_OUT_OF_MEMORY;
    }

    written = WideCharToMultiByte(CP_UTF8, 0, prompt, -1, utf8, utf8_len, NULL, NULL);
    if (written <= 0)
    {
        free(utf8);
        return PRO_TK_GENERAL_ERROR;
    }

    file = fopen(CODEX_PROMPT_QUEUE_FILE, "wb");
    if (file == NULL)
    {
        free(utf8);
        return PRO_TK_GENERAL_ERROR;
    }

    fwrite(utf8, 1, (size_t)(written - 1), file);
    fputc('\n', file);
    fclose(file);
    free(utf8);
    return PRO_TK_NO_ERROR;
}

static ProError CodexLaunchHotReloadWorker(void)
{
    wchar_t workspace_root[512];
    wchar_t command_line[2048];
    ProError status;

    status = CodexGetWorkspaceRoot(workspace_root, sizeof(workspace_root) / sizeof(workspace_root[0]));
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    swprintf(
        command_line,
        sizeof(command_line) / sizeof(command_line[0]),
        L"\"%ls\" -NoProfile -ExecutionPolicy Bypass -File \"%ls\\run_js.ps1\" creo_hot_reload_worker.js --prompt-file \"%ls\"",
        CODEX_POWERSHELL,
        workspace_root,
        CODEX_PROMPT_QUEUE_FILE);

    return CodexLaunchProcess(command_line, workspace_root);
}

static int CodexPromptDialogOkAction(char *dialog, char *component, ProAppData data)
{
    CodexPromptData *prompt_data = (CodexPromptData *)data;
    if (prompt_data != NULL && prompt_data->input != NULL)
    {
        ProUIInputpanelValueGet(CODEX_PROMPT_DIALOG, (char *)CODEX_PROMPT_INPUT_PANEL, prompt_data->input);
    }
    ProUIDialogExit(CODEX_PROMPT_DIALOG, PRO_TK_NO_ERROR);
    return 0;
}

static int CodexPromptDialogCancelAction(char *dialog, char *component, ProAppData data)
{
    ProUIDialogExit(CODEX_PROMPT_DIALOG, PRO_TK_GENERAL_ERROR);
    return 0;
}

static int CodexPromptDialogInputAction(char *dialog, char *component, ProAppData data)
{
    wchar_t *value = NULL;
    CodexPromptData *prompt_data = (CodexPromptData *)data;

    ProUIInputpanelValueGet(CODEX_PROMPT_DIALOG, (char *)CODEX_PROMPT_INPUT_PANEL, &value);
    if (value != NULL && wcslen(value) > 0)
    {
        ProUIPushbuttonEnable(CODEX_PROMPT_DIALOG, (char *)CODEX_PROMPT_OK);
        if (prompt_data != NULL && prompt_data->limit != PRO_VALUE_UNUSED && (int)wcslen(value) > prompt_data->limit)
        {
            wchar_t *truncated_value = (wchar_t *)calloc((size_t)prompt_data->limit + 1, sizeof(wchar_t));
            if (truncated_value != NULL)
            {
                memcpy(truncated_value, value, (size_t)prompt_data->limit * sizeof(wchar_t));
                ProUIInputpanelValueSet(CODEX_PROMPT_DIALOG, (char *)CODEX_PROMPT_INPUT_PANEL, truncated_value);
                free(truncated_value);
            }
        }
    }
    else
    {
        ProUIPushbuttonDisable(CODEX_PROMPT_DIALOG, (char *)CODEX_PROMPT_OK);
    }

    if (value != NULL)
    {
        ProWstringFree(value);
    }
    return 0;
}

static ProError CodexPromptForNaturalLanguage(wchar_t **input)
{
    CodexPromptData data;
    wchar_t title[] = L"Codex Prompt & Queue";
    wchar_t label[] = L"Describe the model you want";
    wchar_t sample_hint[] = L"Type a natural-language instruction, then press OK to queue the latest planner logic.";
    wchar_t wide_title[PRO_LINE_SIZE];
    wchar_t wide_label[PRO_LINE_SIZE];
    wchar_t wide_hint[PRO_LINE_SIZE];
    int exit_status = PRO_TK_GENERAL_ERROR;
    ProError status;

    if (input == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *input = NULL;
    data.input = input;
    data.limit = 512;

    status = ProUIDialogCreate(CODEX_PROMPT_DIALOG, CODEX_PROMPT_DIALOG);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    ProStringToWstring(wide_title, title);
    ProUIDialogTitleSet(CODEX_PROMPT_DIALOG, wide_title);
    ProStringToWstring(wide_label, label);
    ProUILabelTextSet(CODEX_PROMPT_DIALOG, (char *)CODEX_PROMPT_TITLE_LABEL, wide_label);
    ProStringToWstring(wide_hint, sample_hint);
    ProUILabelTextSet(CODEX_PROMPT_DIALOG, (char *)CODEX_PROMPT_MESSAGE_LABEL, wide_hint);
    ProUIInputpanelHelptextSet(CODEX_PROMPT_DIALOG, (char *)CODEX_PROMPT_INPUT_PANEL, wide_hint);
    ProUIInputpanelColumnsSet(CODEX_PROMPT_DIALOG, (char *)CODEX_PROMPT_INPUT_PANEL, 72);
    ProUIInputpanelMaxlenSet(CODEX_PROMPT_DIALOG, (char *)CODEX_PROMPT_INPUT_PANEL, data.limit);
    ProUIInputpanelInputtypeSet(CODEX_PROMPT_DIALOG, (char *)CODEX_PROMPT_INPUT_PANEL, PROUIINPUTTYPE_WSTRING);
    ProUIInputpanelEditable(CODEX_PROMPT_DIALOG, (char *)CODEX_PROMPT_INPUT_PANEL);
    ProUIInputpanelValueSet(CODEX_PROMPT_DIALOG, (char *)CODEX_PROMPT_INPUT_PANEL, L"");

    ProUIPushbuttonDisable(CODEX_PROMPT_DIALOG, (char *)CODEX_PROMPT_OK);
    ProUIPushbuttonActivateActionSet(
        CODEX_PROMPT_DIALOG,
        (char *)CODEX_PROMPT_OK,
        (ProUIAction)CodexPromptDialogOkAction,
        (ProAppData)&data);
    ProUIPushbuttonActivateActionSet(
        CODEX_PROMPT_DIALOG,
        (char *)CODEX_PROMPT_CANCEL,
        (ProUIAction)CodexPromptDialogCancelAction,
        NULL);
    ProUIInputpanelInputActionSet(
        CODEX_PROMPT_DIALOG,
        (char *)CODEX_PROMPT_INPUT_PANEL,
        (ProUIAction)CodexPromptDialogInputAction,
        (ProAppData)&data);

    ProUIDialogActivate(CODEX_PROMPT_DIALOG, &exit_status);
    ProUIDialogDestroy(CODEX_PROMPT_DIALOG);
    return exit_status;
}

static void CodexAppendDebugStatus(const char *stage, ProError status)
{
    char line[160];
    snprintf(line, sizeof(line), "trace:%s=%d(%s)", stage, status, CodexErrorLabel(status));
    CodexAppendDebugFile(line);
}

static void CodexAppendFeatureErrors(char *target, size_t target_size, ProErrorlist *errors)
{
    char fragment[128];

    if (errors == NULL || errors->error_number <= 0 || errors->error_list == NULL)
    {
        CodexAppendText(target, target_size, "; no feature detail");
        return;
    }

    snprintf(
        fragment,
        sizeof(fragment),
        "; feat errs=%d first(id=%d,type=%d,err=%d)",
        errors->error_number,
        errors->error_list[0].err_item_id,
        errors->error_list[0].err_item_type,
        errors->error_list[0].error);
    CodexAppendText(target, target_size, fragment);
}

static const char *CodexErrorLabel(ProError status)
{
    switch (status)
    {
    case PRO_TK_NO_ERROR:
        return "NO_ERROR";
    case PRO_TK_GENERAL_ERROR:
        return "GENERAL_ERROR";
    case PRO_TK_BAD_INPUTS:
        return "BAD_INPUTS";
    case PRO_TK_E_NOT_FOUND:
        return "E_NOT_FOUND";
    case PRO_TK_OUT_OF_MEMORY:
        return "OUT_OF_MEMORY";
    case PRO_TK_INVALID_TYPE:
        return "INVALID_TYPE";
    case PRO_TK_INVALID_PTR:
        return "INVALID_PTR";
    case PRO_TK_UNSUPPORTED:
        return "UNSUPPORTED";
    case PRO_TK_INCOMPLETE:
        return "INCOMPLETE";
    default:
        return "OTHER";
    }
}

static void CodexAppendStageStatus(
    char *target,
    size_t target_size,
    const char *stage,
    ProError status)
{
    char fragment[128];
    snprintf(fragment, sizeof(fragment), "; %s=%d(%s)", stage, status, CodexErrorLabel(status));
    CodexAppendText(target, target_size, fragment);
}

static void CodexDebugStepStatusLine(
    const char *stage,
    ProError status,
    char *last_step,
    size_t last_step_size)
{
    char line[192];
    snprintf(line, sizeof(line), "%s=%d(%s)", stage, status, CodexErrorLabel(status));
    CodexAppendDebugFile(line);
    if (last_step != NULL && last_step_size > 0)
    {
        snprintf(last_step, last_step_size, "%s", line);
    }
}

static ProError CodexSelectionModelitemNameGet(
    ProSelection selection,
    char *name_out,
    size_t name_out_size)
{
    ProError status;
    ProModelitem model_item;
    ProName wname;

    if (name_out == NULL || name_out_size == 0)
    {
        return PRO_TK_BAD_INPUTS;
    }

    name_out[0] = '\0';
    memset(&model_item, 0, sizeof(model_item));
    status = ProSelectionModelitemGet(selection, &model_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProModelitemNameGet(&model_item, wname);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    ProWstringToString(name_out, wname);
    return PRO_TK_NO_ERROR;
}

static ProError CodexSelectionToSurface(
    ProSelection selection,
    ProSolid solid,
    ProSurface *surface_out)
{
    ProError status;
    ProModelitem model_item;

    if (selection == NULL || solid == NULL || surface_out == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *surface_out = NULL;
    memset(&model_item, 0, sizeof(model_item));
    status = ProSelectionModelitemGet(selection, &model_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    return ProGeomitemToSurface((ProGeomitem *)&model_item, surface_out);
}

typedef struct CodexFeatureSurfaceVisitContext
{
    ProSelection selection;
} CodexFeatureSurfaceVisitContext;

typedef enum CodexDatumReferenceKind
{
    CODEX_DATUM_REF_UNKNOWN = 0,
    CODEX_DATUM_REF_PLANAR_SURFACE = 1,
    CODEX_DATUM_REF_CSYS = 2
} CodexDatumReferenceKind;

static ProError CodexVisitFirstFeatureSurface(
    ProGeomitem *p_handle,
    ProError status,
    ProAppData app_data)
{
    CodexFeatureSurfaceVisitContext *context = (CodexFeatureSurfaceVisitContext *)app_data;

    if (status != PRO_TK_NO_ERROR || context == NULL || p_handle == NULL)
    {
        return status != PRO_TK_NO_ERROR ? status : PRO_TK_BAD_INPUTS;
    }

    if (context->selection != NULL)
    {
        return PRO_TK_GENERAL_ERROR;
    }

    return ProSelectionAlloc(NULL, (ProModelitem *)p_handle, &context->selection);
}

static ProError CodexFindNamedProjectionPlaneSelection(
    ProSolid solid,
    const wchar_t *name,
    ProSelection *selection)
{
    ProError status = PRO_TK_NO_ERROR;
    ProModelitem model_item;
    CodexFeatureSurfaceVisitContext visit_context;

    if (selection == NULL || name == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *selection = NULL;
    memset(&model_item, 0, sizeof(model_item));
    memset(&visit_context, 0, sizeof(visit_context));

    status = ProModelitemByNameInit((ProMdl)solid, PRO_FEATURE, (wchar_t *)name, &model_item);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProFeatureGeomitemVisit(
            (ProFeature *)&model_item,
            PRO_SURFACE,
            CodexVisitFirstFeatureSurface,
            NULL,
            (ProAppData)&visit_context);
        if (status == PRO_TK_NO_ERROR && visit_context.selection != NULL)
        {
            *selection = visit_context.selection;
            visit_context.selection = NULL;
            return PRO_TK_NO_ERROR;
        }
    }

    return CodexFindNamedSurfaceSelection(solid, name, selection);
}

static ProError CodexFindNamedDatumPlaneReferenceSelection(
    ProSolid solid,
    const wchar_t *name,
    ProSelection *selection,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status = PRO_TK_NO_ERROR;
    ProModelitem model_item;
    ProSurface surface = NULL;
    ProSrftype surface_type;
    CodexFeatureSurfaceVisitContext visit_context;
    char local_log[512] = "";

    if (selection == NULL || name == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *selection = NULL;
    memset(&model_item, 0, sizeof(model_item));
    memset(&visit_context, 0, sizeof(visit_context));

    status = ProModelitemByNameInit((ProMdl)solid, PRO_SURFACE, (wchar_t *)name, &model_item);
    CodexAppendStageStatus(local_log, sizeof(local_log), "named_plane_surface_lookup", status);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProSelectionAlloc(NULL, &model_item, selection);
        CodexAppendStageStatus(local_log, sizeof(local_log), "named_plane_surface_sel", status);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexSelectionToSurface(*selection, solid, &surface);
        CodexAppendStageStatus(local_log, sizeof(local_log), "named_plane_surface_cast", status);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProSurfaceTypeGet(surface, &surface_type);
        CodexAppendStageStatus(local_log, sizeof(local_log), "named_plane_surface_type", status);
        if (status == PRO_TK_NO_ERROR && surface_type != PRO_SRF_PLANE)
        {
            status = PRO_TK_BAD_INPUTS;
            CodexAppendText(local_log, sizeof(local_log), "; named_plane_surface_not_planar");
        }
    }

    if (status != PRO_TK_NO_ERROR)
    {
        if (*selection != NULL)
        {
            ProSelectionFree(selection);
        }

        memset(&model_item, 0, sizeof(model_item));
        status = ProModelitemByNameInit((ProMdl)solid, PRO_FEATURE, (wchar_t *)name, &model_item);
        CodexAppendStageStatus(local_log, sizeof(local_log), "named_plane_feature_lookup", status);
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProFeatureGeomitemVisit(
                (ProFeature *)&model_item,
                PRO_SURFACE,
                CodexVisitFirstFeatureSurface,
                NULL,
                (ProAppData)&visit_context);
            CodexAppendStageStatus(local_log, sizeof(local_log), "named_plane_feature_surface_visit", status);
        }
        if (status == PRO_TK_NO_ERROR && visit_context.selection == NULL)
        {
            status = PRO_TK_E_NOT_FOUND;
            CodexAppendText(local_log, sizeof(local_log), "; named_plane_feature_surface_missing");
        }
        if (status == PRO_TK_NO_ERROR)
        {
            *selection = visit_context.selection;
            visit_context.selection = NULL;
            status = CodexSelectionToSurface(*selection, solid, &surface);
            CodexAppendStageStatus(local_log, sizeof(local_log), "named_plane_feature_surface_cast", status);
        }
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProSurfaceTypeGet(surface, &surface_type);
            CodexAppendStageStatus(local_log, sizeof(local_log), "named_plane_feature_surface_type", status);
            if (status == PRO_TK_NO_ERROR && surface_type != PRO_SRF_PLANE)
            {
                status = PRO_TK_BAD_INPUTS;
                CodexAppendText(local_log, sizeof(local_log), "; named_plane_feature_surface_not_planar");
            }
        }
    }

    if (visit_context.selection != NULL)
    {
        ProSelectionFree(&visit_context.selection);
    }
    if (status != PRO_TK_NO_ERROR && *selection != NULL)
    {
        ProSelectionFree(selection);
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", local_log);
    }
    return status;
}

static ProError CodexCreateOffsetDatumPlaneSelection(
    ProSolid solid,
    ProSelection reference_sel,
    double offset_value,
    const wchar_t *feature_name,
    ProSelection *plane_sel_out,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status = PRO_TK_NO_ERROR;
    ProErrorlist errors;
    ProFeature feature;
    ProSelection model_sel = NULL;
    ProElement tree = NULL;
    ProElement constrs_elem = NULL;
    ProElement constr_elem = NULL;
    ProModelitem surf_modelitem;
    ProModelitem model_modelitem;
    ProAsmcomppath comp_path;
    ProFeatureCreateOptions *opts = NULL;
    CodexFeatureSurfaceVisitContext visit_context;
    char stage_log[640] = "";
    ProElempathItem constr_path[] = {
        {PRO_ELEM_PATH_ITEM_TYPE_ID, PRO_E_DTMPLN_CONSTRAINTS}
    };
    CodexElemTreeData dtmpln[] = {
        {0, PRO_E_FEATURE_TREE, {(ProValueDataType)-1}},
        {1, PRO_E_FEATURE_TYPE, {PRO_VALUE_TYPE_INT}},
        {1, PRO_E_DTMPLN_CONSTRAINTS, {(ProValueDataType)-1}}
    };
    CodexElemTreeData constr_dtmpln[] = {
        {0, PRO_E_DTMPLN_CONSTRAINT, {(ProValueDataType)-1}},
        {1, PRO_E_DTMPLN_CONSTR_TYPE, {PRO_VALUE_TYPE_INT}},
        {1, PRO_E_DTMPLN_CONSTR_REF, {PRO_VALUE_TYPE_SELECTION}}
    };
    CodexElemTreeData offs_dtmpln[] = {
        {1, PRO_E_DTMPLN_CONSTR_REF_OFFSET, {PRO_VALUE_TYPE_DOUBLE}}
    };

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&surf_modelitem, 0, sizeof(surf_modelitem));
    memset(&model_modelitem, 0, sizeof(model_modelitem));
    memset(&comp_path, 0, sizeof(comp_path));
    memset(&visit_context, 0, sizeof(visit_context));
    if (plane_sel_out != NULL)
    {
        *plane_sel_out = NULL;
    }
    if (reference_sel == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    dtmpln[1].data.v.i = PRO_FEAT_DATUM;
    constr_dtmpln[1].data.v.i = PRO_DTMPLN_OFFS;
    constr_dtmpln[2].data.v.r = reference_sel;
    offs_dtmpln[0].data.v.d = offset_value;

    status = CodexOfficialElemtreeCreate(dtmpln, sizeof(dtmpln) / sizeof(dtmpln[0]), NULL, &tree);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "datum_alloc_root", status);
    CodexDebugStepStatusLine("datum_step_alloc_root", status, NULL, 0);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "datum_set_feature_type", status);
    CodexDebugStepStatusLine("datum_step_set_feature_type", status, NULL, 0);
    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexOfficialElemtreeElementGet(tree, constr_path, sizeof(constr_path) / sizeof(constr_path[0]), &constrs_elem);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "datum_add_constraints", status);
    CodexDebugStepStatusLine("datum_step_add_constraints", status, NULL, 0);
    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexOfficialElemtreeCreate(
            constr_dtmpln,
            sizeof(constr_dtmpln) / sizeof(constr_dtmpln[0]),
            NULL,
            &constr_elem);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "datum_add_constraint", status);
    CodexDebugStepStatusLine("datum_step_add_constraint", status, NULL, 0);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "datum_set_constr_type", status);
    CodexDebugStepStatusLine("datum_step_set_constr_type", status, NULL, 0);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "datum_set_constr_ref", status);
    CodexDebugStepStatusLine("datum_step_set_constr_ref", status, NULL, 0);
    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexOfficialElemtreeCreate(
            offs_dtmpln,
            sizeof(offs_dtmpln) / sizeof(offs_dtmpln[0]),
            constr_elem,
            &constr_elem);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "datum_set_offset", status);
    CodexDebugStepStatusLine("datum_step_set_offset", status, NULL, 0);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProElemtreeElementAdd(constrs_elem, NULL, constr_elem);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "datum_attach_constraint", status);
    CodexDebugStepStatusLine("datum_step_attach_constraint", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    if (status == PRO_TK_NO_ERROR && feature_name != NULL && feature_name[0] != L'\0')
    {
        ProElement elem_feature_name = NULL;
        status = ProElementAlloc(PRO_E_STD_FEATURE_NAME, &elem_feature_name);
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProElementWstringSet(elem_feature_name, (wchar_t *)feature_name);
        }
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProElemtreeElementAdd(tree, NULL, elem_feature_name);
        }
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "datum_set_feature_name", status);
        CodexDebugStepStatusLine("datum_step_set_feature_name", status, NULL, 0);
    }

    status = ProSelectionAsmcomppathGet(reference_sel, &comp_path);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProSelectionModelitemGet(reference_sel, &surf_modelitem);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProMdlToModelitem(surf_modelitem.owner, &model_modelitem);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProSelectionAlloc(&comp_path, &model_modelitem, &model_sel);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "datum_owner_model_sel", status);
    CodexDebugStepStatusLine("datum_step_owner_model_sel", status, NULL, 0);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_NO_OPTS;
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "datum_prepare_create", status);
    CodexDebugStepStatusLine("datum_step_prepare_create", status, NULL, 0);
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsCreate(model_sel, tree, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "datum_create", status);
    CodexDebugStepStatusLine("datum_step_create", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendFeatureErrors(stage_log, sizeof(stage_log), &errors);
        if (errors.error_number > 0 && errors.error_list != NULL)
        {
            char err_line[192];
            snprintf(
                err_line,
                sizeof(err_line),
                "datum_step_create_err=cnt:%d;first_id:%d;first_type:%d;first_err:%d",
                errors.error_number,
                errors.error_list[0].err_item_id,
                errors.error_list[0].err_item_type,
                errors.error_list[0].error);
            CodexAppendDebugFile(err_line);
        }
    }
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    if (plane_sel_out != NULL)
    {
        status = ProFeatureGeomitemVisit(
            &feature,
            PRO_SURFACE,
            CodexVisitFirstFeatureSurface,
            NULL,
            (ProAppData)&visit_context);
        if (status == PRO_TK_NO_ERROR && visit_context.selection != NULL)
        {
            *plane_sel_out = visit_context.selection;
            visit_context.selection = NULL;
        }
    }
    (void)feature_name;
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "datum_create_done_no_visit", status);
    CodexDebugStepStatusLine("datum_step_done_no_visit", status, NULL, 0);

cleanup:
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", stage_log);
    }
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    if (visit_context.selection != NULL) ProSelectionFree(&visit_context.selection);
    if (tree != NULL) ProElementFree(&tree);
    return status;
}

static ProError CodexCreateCustomSketchPlaneSet(
    ProSolid solid,
    ProSelection *place_plane_sel,
    ProSelection *orient_plane_sel,
    ProSelection *project_aux_sel,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProSelection seed_place = NULL;
    ProSelection seed_orient = NULL;
    ProSelection seed_aux = NULL;
    char local_log[1024] = "";
    char datum_log[256] = "";

    if (place_plane_sel == NULL || orient_plane_sel == NULL || project_aux_sel == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *place_plane_sel = NULL;
    *orient_plane_sel = NULL;
    *project_aux_sel = NULL;

    CodexAppendDebugFile("custom_plane_test=seed_lookup_begin");
    status = CodexFindNamedSurfaceSelection(solid, L"FRONT", &seed_place);
    CodexAppendStageStatus(local_log, sizeof(local_log), "custom_seed_front", status);
    CodexAppendDebugFile(local_log);
    if (status == PRO_TK_NO_ERROR) status = CodexFindNamedSurfaceSelection(solid, L"TOP", &seed_orient);
    CodexAppendStageStatus(local_log, sizeof(local_log), "custom_seed_top", status);
    CodexAppendDebugFile(local_log);
    if (status == PRO_TK_NO_ERROR) status = CodexFindNamedSurfaceSelection(solid, L"RIGHT", &seed_aux);
    CodexAppendStageStatus(local_log, sizeof(local_log), "custom_seed_right", status);
    CodexAppendDebugFile(local_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    CodexAppendDebugFile("custom_plane_test=create_place_plane_begin; offset=5.0");
    status = CodexCreateOffsetDatumPlaneSelection(solid, seed_place, 5.0, L"CDEX_SKETCH_PLACE", place_plane_sel, datum_log, sizeof(datum_log));
    CodexAppendText(local_log, sizeof(local_log), "; ");
    CodexAppendText(local_log, sizeof(local_log), datum_log);
    CodexAppendDebugFile(datum_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    memset(datum_log, 0, sizeof(datum_log));
    CodexAppendDebugFile("custom_plane_test=create_orient_plane_begin; offset=10.0");
    status = CodexCreateOffsetDatumPlaneSelection(solid, seed_orient, 10.0, L"CDEX_SKETCH_ORIENT", orient_plane_sel, datum_log, sizeof(datum_log));
    CodexAppendText(local_log, sizeof(local_log), "; ");
    CodexAppendText(local_log, sizeof(local_log), datum_log);
    CodexAppendDebugFile(datum_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    memset(datum_log, 0, sizeof(datum_log));
    CodexAppendDebugFile("custom_plane_test=create_aux_plane_begin; offset=15.0");
    status = CodexCreateOffsetDatumPlaneSelection(solid, seed_aux, 15.0, L"CDEX_SKETCH_AUX", project_aux_sel, datum_log, sizeof(datum_log));
    CodexAppendText(local_log, sizeof(local_log), "; ");
    CodexAppendText(local_log, sizeof(local_log), datum_log);
    CodexAppendDebugFile(datum_log);

cleanup:
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", local_log);
    }
    if (seed_place != NULL) ProSelectionFree(&seed_place);
    if (seed_orient != NULL) ProSelectionFree(&seed_orient);
    if (seed_aux != NULL) ProSelectionFree(&seed_aux);
    if (status != PRO_TK_NO_ERROR)
    {
        if (*place_plane_sel != NULL) ProSelectionFree(place_plane_sel);
        if (*orient_plane_sel != NULL) ProSelectionFree(orient_plane_sel);
        if (*project_aux_sel != NULL) ProSelectionFree(project_aux_sel);
    }
    return status;
}

static ProError CodexCustomPlanePreflight(
    ProSolid solid,
    ProSelection *seed_place,
    ProSelection *seed_orient,
    ProSelection *seed_aux,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status = PRO_TK_NO_ERROR;
    char local_log[1024] = "";

    if (seed_place == NULL || seed_orient == NULL || seed_aux == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *seed_place = NULL;
    *seed_orient = NULL;
    *seed_aux = NULL;

    CodexAppendDebugFile("custom_plane_preflight=seed_lookup_begin");
    status = CodexFindNamedSurfaceSelection(solid, L"FRONT", seed_place);
    CodexAppendStageStatus(local_log, sizeof(local_log), "custom_seed_front", status);
    CodexAppendDebugFile(local_log);
    if (status == PRO_TK_NO_ERROR) status = CodexFindNamedSurfaceSelection(solid, L"TOP", seed_orient);
    CodexAppendStageStatus(local_log, sizeof(local_log), "custom_seed_top", status);
    CodexAppendDebugFile(local_log);
    if (status == PRO_TK_NO_ERROR) status = CodexFindNamedSurfaceSelection(solid, L"RIGHT", seed_aux);
    CodexAppendStageStatus(local_log, sizeof(local_log), "custom_seed_right", status);
    CodexAppendDebugFile(local_log);

    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", local_log);
    }
    return status;
}

static ProError CodexCreateSingleCustomPlane(
    ProSolid solid,
    const wchar_t *seed_name,
    double offset_value,
    const wchar_t *feature_name,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProSelection seed_sel = NULL;
    ProSelection new_plane_sel = NULL;
    char local_log[1024] = "";
    char create_log[512] = "";
    char resolve_log[512] = "";

    if (seed_name == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    status = CodexFindNamedDatumPlaneReferenceSelection(
        solid,
        seed_name,
        &seed_sel,
        resolve_log,
        sizeof(resolve_log));
    CodexAppendStageStatus(local_log, sizeof(local_log), "single_plane_seed_lookup", status);
    if (resolve_log[0] != '\0')
    {
        CodexAppendText(local_log, sizeof(local_log), "; ");
        CodexAppendText(local_log, sizeof(local_log), resolve_log);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexCreateOffsetDatumPlaneSelection(
            solid,
            seed_sel,
            offset_value,
            feature_name,
            &new_plane_sel,
            create_log,
            sizeof(create_log));
        CodexAppendText(local_log, sizeof(local_log), "; ");
        CodexAppendText(local_log, sizeof(local_log), create_log);
    }

    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", local_log);
    }
    if (new_plane_sel != NULL) ProSelectionFree(&new_plane_sel);
    if (seed_sel != NULL) ProSelectionFree(&seed_sel);
    return status;
}

static ProError CodexMapNamedDatumReferenceToCsysAxis(
    const char *reference_name,
    int *axis_type,
    char *debug_log,
    size_t debug_log_size)
{
    if (axis_type == NULL || reference_name == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    if (_stricmp(reference_name, "FRONT") == 0)
    {
        *axis_type = PRO_DTMPLN_OFF_CSYS_X;
    }
    else if (_stricmp(reference_name, "TOP") == 0)
    {
        *axis_type = PRO_DTMPLN_OFF_CSYS_Y;
    }
    else if (_stricmp(reference_name, "RIGHT") == 0)
    {
        *axis_type = PRO_DTMPLN_OFF_CSYS_Z;
    }
    else
    {
        if (debug_log != NULL && debug_log_size > 0)
        {
            snprintf(debug_log, debug_log_size, "named_ref_axis_map=unsupported:%s", reference_name);
        }
        return PRO_TK_BAD_INPUTS;
    }

    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "named_ref_axis_map=%s->%d", reference_name, *axis_type);
    }
    return PRO_TK_NO_ERROR;
}

static ProError CodexCreateDefaultDatumPlane(
    ProSolid solid,
    int def_constr_type,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status = PRO_TK_NO_ERROR;
    ProErrorlist errors;
    ProElement root = NULL;
    ProElement feature_type = NULL;
    ProElement constraints = NULL;
    ProElement constraint = NULL;
    ProElement constr_type = NULL;
    ProSelection model_sel = NULL;
    ProModelitem model_item;
    ProFeature feature;
    ProFeatureCreateOptions *opts = NULL;
    char stage_log[512] = "";

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&model_item, 0, sizeof(model_item));

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "default_plane_alloc_root", status);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_DATUM, &feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, feature_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "default_plane_set_feature_type", status);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_DTMPLN_CONSTRAINTS, &constraints);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, constraints);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "default_plane_add_constraints", status);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_DTMPLN_CONSTRAINT, &constraint);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(constraints, NULL, constraint);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "default_plane_add_constraint", status);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_DTMPLN_CONSTR_TYPE, def_constr_type, &constr_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(constraint, NULL, constr_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "default_plane_set_constr_type", status);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "default_plane_model_to_item", status);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "default_plane_model_sel", status);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_NO_OPTS;
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "default_plane_prepare_opts", status);
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "default_plane_create", status);

cleanup:
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", stage_log);
    }
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    if (root != NULL) ProElementFree(&root);
    return status;
}

static ProError CodexCreateCsysOffsetDatumPlane(
    ProSolid solid,
    ProSelection csys_sel,
    int axis_type,
    double offset_value,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status = PRO_TK_NO_ERROR;
    ProErrorlist errors;
    ProElement tree = NULL;
    ProElement constrs_elem = NULL;
    ProElement constr_elem = NULL;
    ProSelection featsel = NULL;
    ProModelitem model_item;
    ProFeature feature;
    ProFeatureCreateOptions *opts = NULL;
    char stage_log[640] = "";
    ProElempathItem constr_path[] = {
        {PRO_ELEM_PATH_ITEM_TYPE_ID, PRO_E_DTMPLN_CONSTRAINTS}
    };
    CodexElemTreeData dtmpln[] = {
        {0, PRO_E_FEATURE_TREE, {(ProValueDataType)-1}},
        {1, PRO_E_FEATURE_TYPE, {PRO_VALUE_TYPE_INT}},
        {1, PRO_E_DTMPLN_CONSTRAINTS, {(ProValueDataType)-1}}
    };
    CodexElemTreeData constr_dtmpln[] = {
        {0, PRO_E_DTMPLN_CONSTRAINT, {(ProValueDataType)-1}},
        {1, PRO_E_DTMPLN_CONSTR_TYPE, {PRO_VALUE_TYPE_INT}},
        {1, PRO_E_DTMPLN_CONSTR_REF, {PRO_VALUE_TYPE_SELECTION}}
    };
    CodexElemTreeData offcsys_dtmpln[] = {
        {1, PRO_E_DTMPLN_OFF_CSYS, {PRO_VALUE_TYPE_INT}},
        {1, PRO_E_DTMPLN_OFF_CSYS_OFFSET, {PRO_VALUE_TYPE_DOUBLE}}
    };

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&model_item, 0, sizeof(model_item));
    if (solid == NULL || csys_sel == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    dtmpln[1].data.v.i = PRO_FEAT_DATUM;
    constr_dtmpln[1].data.v.i = PRO_DTMPLN_OFFS;
    constr_dtmpln[2].data.v.r = csys_sel;
    offcsys_dtmpln[0].data.v.i = axis_type;
    offcsys_dtmpln[1].data.v.d = offset_value;

    status = CodexOfficialElemtreeCreate(dtmpln, sizeof(dtmpln) / sizeof(dtmpln[0]), NULL, &tree);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "csys_plane_alloc_root", status);
    CodexDebugStepStatusLine("csys_step_alloc_root", status, NULL, 0);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "csys_plane_set_feature_type", status);
    CodexDebugStepStatusLine("csys_step_set_feature_type", status, NULL, 0);
    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexOfficialElemtreeElementGet(tree, constr_path, sizeof(constr_path) / sizeof(constr_path[0]), &constrs_elem);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "csys_plane_add_constraints", status);
    CodexDebugStepStatusLine("csys_step_add_constraints", status, NULL, 0);
    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexOfficialElemtreeCreate(
            constr_dtmpln,
            sizeof(constr_dtmpln) / sizeof(constr_dtmpln[0]),
            NULL,
            &constr_elem);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "csys_plane_add_constraint", status);
    CodexDebugStepStatusLine("csys_step_add_constraint", status, NULL, 0);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "csys_plane_set_constr_type", status);
    CodexDebugStepStatusLine("csys_step_set_constr_type", status, NULL, 0);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "csys_plane_set_constr_ref", status);
    CodexDebugStepStatusLine("csys_step_set_constr_ref", status, NULL, 0);
    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexOfficialElemtreeCreate(
            offcsys_dtmpln,
            sizeof(offcsys_dtmpln) / sizeof(offcsys_dtmpln[0]),
            constr_elem,
            &constr_elem);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "csys_plane_set_axis", status);
    CodexDebugStepStatusLine("csys_step_set_axis", status, NULL, 0);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "csys_plane_set_offset", status);
    CodexDebugStepStatusLine("csys_step_set_offset", status, NULL, 0);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProElemtreeElementAdd(constrs_elem, NULL, constr_elem);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "csys_plane_set_offset", status);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProSelectionAlloc(NULL, &model_item, &featsel);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "csys_plane_owner_model_sel", status);
    CodexDebugStepStatusLine("csys_step_owner_model_sel", status, NULL, 0);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_NO_OPTS;
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "csys_plane_prepare_opts", status);
    CodexDebugStepStatusLine("csys_step_prepare_create", status, NULL, 0);
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsCreate(featsel, tree, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "csys_plane_create", status);
    CodexDebugStepStatusLine("csys_step_create", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendFeatureErrors(stage_log, sizeof(stage_log), &errors);
        if (errors.error_number > 0 && errors.error_list != NULL)
        {
            char err_line[192];
            snprintf(
                err_line,
                sizeof(err_line),
                "csys_step_create_err=cnt:%d;first_id:%d;first_type:%d;first_err:%d",
                errors.error_number,
                errors.error_list[0].err_item_id,
                errors.error_list[0].err_item_type,
                errors.error_list[0].error);
            CodexAppendDebugFile(err_line);
        }
    }

cleanup:
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", stage_log);
    }
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (featsel != NULL) ProSelectionFree(&featsel);
    if (tree != NULL) ProElementFree(&tree);
    return status;
}

static ProError CodexCopySurfaceSelectionOfficial(
    ProSolid solid,
    ProSurface surface,
    ProSelection *selection_copy)
{
    ProError status;
    ProSelection temp_selection = NULL;
    ProModelitem model_item;

    if (solid == NULL || surface == NULL || selection_copy == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *selection_copy = NULL;
    memset(&model_item, 0, sizeof(model_item));

    status = ProSurfaceToGeomitem(solid, surface, (ProGeomitem *)&model_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSelectionAlloc(NULL, &model_item, &temp_selection);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSelectionSet(temp_selection, NULL, &model_item);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProSelectionDisplay(temp_selection);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProSelectionCopy(temp_selection, selection_copy);
    }

    ProSelectionFree(&temp_selection);
    return status;
}

static int CodexPlaceholderOrientDirChoose(
    ProSelection place_plane_sel,
    ProSelection orient_plane_sel)
{
    ProError status;
    char place_name[PRO_NAME_SIZE] = "";
    char orient_name[PRO_NAME_SIZE] = "";
    char line[256];

    (void)place_plane_sel;
    status = CodexSelectionModelitemNameGet(orient_plane_sel, orient_name, sizeof(orient_name));
    if (status == PRO_TK_NO_ERROR)
    {
        if (_stricmp(orient_name, "TOP") == 0)
        {
            snprintf(line, sizeof(line), "second_placeholder_orient_rule=name:%s->UP", orient_name);
            CodexAppendDebugFile(line);
            return PRO_SEC_ORIENT_DIR_UP;
        }
        if (_stricmp(orient_name, "BOTTOM") == 0)
        {
            snprintf(line, sizeof(line), "second_placeholder_orient_rule=name:%s->DOWN", orient_name);
            CodexAppendDebugFile(line);
            return PRO_SEC_ORIENT_DIR_DOWN;
        }
        if (_stricmp(orient_name, "RIGHT") == 0)
        {
            snprintf(line, sizeof(line), "second_placeholder_orient_rule=name:%s->RIGHT", orient_name);
            CodexAppendDebugFile(line);
            return PRO_SEC_ORIENT_DIR_RIGHT;
        }
        if (_stricmp(orient_name, "LEFT") == 0)
        {
            snprintf(line, sizeof(line), "second_placeholder_orient_rule=name:%s->LEFT", orient_name);
            CodexAppendDebugFile(line);
            return PRO_SEC_ORIENT_DIR_LEFT;
        }
        if (_stricmp(orient_name, "FRONT") == 0)
        {
            snprintf(line, sizeof(line), "second_placeholder_orient_rule=name:%s->RIGHT", orient_name);
            CodexAppendDebugFile(line);
            return PRO_SEC_ORIENT_DIR_RIGHT;
        }
        if (_stricmp(orient_name, "BACK") == 0)
        {
            snprintf(line, sizeof(line), "second_placeholder_orient_rule=name:%s->LEFT", orient_name);
            CodexAppendDebugFile(line);
            return PRO_SEC_ORIENT_DIR_LEFT;
        }
    }

    status = CodexSelectionModelitemNameGet(place_plane_sel, place_name, sizeof(place_name));
    if (status == PRO_TK_NO_ERROR)
    {
        snprintf(line, sizeof(line), "second_placeholder_orient_rule=fallback_place:%s->UP", place_name);
        CodexAppendDebugFile(line);
    }
    else
    {
        CodexAppendDebugFile("second_placeholder_orient_rule=fallback_default->UP");
    }
    return PRO_SEC_ORIENT_DIR_UP;
}

typedef struct CodexFeaturePresenceContext
{
    int non_csys_public_feature_count;
    int public_feature_count;
} CodexFeaturePresenceContext;

typedef struct CodexFeatureMethodContext
{
    int modeling_feature_count;
    int protrusion_feature_count;
    int hole_feature_count;
    int round_feature_count;
    int chamfer_feature_count;
    int cut_feature_count;
    int curve_feature_count;
    int sketch_feature_count;
    int sketch_closed_loop_feature_count;
    int sketch_setup_plane_feature_count;
    int sketch_total_entity_count;
    int dimension_observed_count;
    int base_dims_count;
    double base_dims[3];
    int cut_dims_count;
    double cut_dims[3];
    int hole_dims_count;
    double hole_dims[2];
    int round_dims_count;
    double round_dims[2];
    char inferred_feature_chain[1024];
    char feature_parameter_chain[4096];
} CodexFeatureMethodContext;

typedef struct CodexDimensionCollectContext
{
    int count;
    int value_count;
    double values[8];
    char buffer[384];
} CodexDimensionCollectContext;

static ProError CodexVisitFeatureDimension(
    ProDimension *dimension,
    ProError status,
    ProAppData app_data)
{
    CodexDimensionCollectContext *context = (CodexDimensionCollectContext *)app_data;
    double value = 0.0;
    ProName symbol_w;
    char symbol_a[PRO_NAME_SIZE];
    char fragment[96];
    ProError local_status;

    if (status != PRO_TK_NO_ERROR || context == NULL || dimension == NULL)
    {
        return PRO_TK_NO_ERROR;
    }

    if (context->count >= 6)
    {
        return PRO_TK_NO_ERROR;
    }

    memset(symbol_w, 0, sizeof(symbol_w));
    memset(symbol_a, 0, sizeof(symbol_a));

    local_status = ProDimensionSymbolGet(dimension, symbol_w);
    if (local_status == PRO_TK_NO_ERROR)
    {
        ProWstringToString(symbol_a, symbol_w);
    }
    else
    {
        snprintf(symbol_a, sizeof(symbol_a), "d%d", context->count + 1);
    }

    local_status = ProDimensionValueGet(dimension, &value);
    if (local_status != PRO_TK_NO_ERROR)
    {
        return PRO_TK_NO_ERROR;
    }

    if (context->buffer[0] != '\0')
    {
        CodexAppendText(context->buffer, sizeof(context->buffer), ",");
    }

    snprintf(fragment, sizeof(fragment), "%s=%.3f", symbol_a, value);
    CodexAppendText(context->buffer, sizeof(context->buffer), fragment);
    if (context->value_count < (int)(sizeof(context->values) / sizeof(context->values[0])))
    {
        context->values[context->value_count++] = value;
    }
    context->count++;
    return PRO_TK_NO_ERROR;
}

static ProError CodexCollectFeatureParameterSnapshot(
    ProFeature *feature,
    char *token_out,
    size_t token_out_size,
    int *dimension_count_out,
    double *dimension_values_out,
    int max_dimension_values,
    int *dimension_values_count_out)
{
    ProError status;
    int feature_number = -1;
    ProFeattype feature_type = (ProFeattype)0;
    const char *feature_type_label = "other";
    CodexDimensionCollectContext dim_context;
    ProElement tree = NULL;
    int has_std_section = 0;
    int has_ext_depth = 0;
    int has_hole_depth = 0;
    int has_remove_material = 0;
    ProElempath path = NULL;
    ProElempathItem item[1];
    ProElement hit_element = NULL;

    if (token_out == NULL || token_out_size == 0 || feature == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    token_out[0] = '\0';
    if (dimension_count_out != NULL) *dimension_count_out = 0;
    if (dimension_values_count_out != NULL) *dimension_values_count_out = 0;

    memset(&dim_context, 0, sizeof(dim_context));

    (void)ProFeatureNumberGet(feature, &feature_number);
    status = ProFeatureTypeGet(feature, &feature_type);
    if (status == PRO_TK_NO_ERROR)
    {
        feature_type_label = CodexFeatureTypeLabel(feature_type);
    }

    status = ProFeatureElemtreeExtract(feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &tree);
    if (status == PRO_TK_NO_ERROR)
    {
        memset(item, 0, sizeof(item));
        item[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;

        status = ProElempathAlloc(&path);
        if (status == PRO_TK_NO_ERROR)
        {
            item[0].path_item.elem_id = PRO_E_STD_SECTION;
            status = ProElempathDataSet(path, item, 1);
            if (status == PRO_TK_NO_ERROR && ProElemtreeElementGet(tree, path, &hit_element) == PRO_TK_NO_ERROR) has_std_section = 1;

            item[0].path_item.elem_id = PRO_E_STD_EXT_DEPTH;
            status = ProElempathDataSet(path, item, 1);
            if (status == PRO_TK_NO_ERROR && ProElemtreeElementGet(tree, path, &hit_element) == PRO_TK_NO_ERROR) has_ext_depth = 1;

            item[0].path_item.elem_id = PRO_E_HOLE_STD_DEPTH;
            status = ProElempathDataSet(path, item, 1);
            if (status == PRO_TK_NO_ERROR && ProElemtreeElementGet(tree, path, &hit_element) == PRO_TK_NO_ERROR) has_hole_depth = 1;

            item[0].path_item.elem_id = PRO_E_REMOVE_MATERIAL;
            status = ProElempathDataSet(path, item, 1);
            if (status == PRO_TK_NO_ERROR && ProElemtreeElementGet(tree, path, &hit_element) == PRO_TK_NO_ERROR) has_remove_material = 1;
        }
    }

    status = ProFeatureDimensionVisit(
        feature,
        CodexVisitFeatureDimension,
        NULL,
        &dim_context);
    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_NOT_FOUND)
    {
        return status;
    }

    if (dimension_count_out != NULL)
    {
        *dimension_count_out = dim_context.count;
    }
    if (dimension_values_out != NULL && max_dimension_values > 0)
    {
        int i;
        int copy_n = dim_context.value_count;
        if (copy_n > max_dimension_values) copy_n = max_dimension_values;
        for (i = 0; i < copy_n; ++i)
        {
            dimension_values_out[i] = dim_context.values[i];
        }
        if (dimension_values_count_out != NULL)
        {
            *dimension_values_count_out = copy_n;
        }
    }

    snprintf(
        token_out,
        token_out_size,
        "F#%d:t=%d(%s);sig[sec=%d,ext=%d,hole=%d,rm=%d]{%s}",
        feature_number,
        (int)feature_type,
        feature_type_label,
        has_std_section,
        has_ext_depth,
        has_hole_depth,
        has_remove_material,
        dim_context.buffer[0] != '\0' ? dim_context.buffer : "no_dim");

    if (path != NULL) ProElempathFree(&path);
    if (tree != NULL) ProElementFree(&tree);
    return PRO_TK_NO_ERROR;
}

static ProError CodexGetFeatureSketchSectionInfo(
    ProFeature *feature,
    int *has_sketch,
    int *entity_count,
    int *is_closed_loop,
    int *has_setup_plane)
{
    ProError status;
    ProElement tree = NULL;
    ProElement sketch_element = NULL;
    ProSection section = NULL;
    ProElement std_section_element = NULL;
    ProElement setup_plane_element = NULL;
    ProElempath sketch_path = NULL;
    ProElempath direct_path = NULL;
    ProElempath setup_plane_path = NULL;
    ProElempathItem path_items_nested[2];
    ProElempathItem path_items_direct[1];
    ProElempathItem path_items_setup[2];
    int *entity_ids = NULL;
    int local_entity_count = 0;
    ProSectionShape shape;

    if (has_sketch != NULL) *has_sketch = 0;
    if (entity_count != NULL) *entity_count = 0;
    if (is_closed_loop != NULL) *is_closed_loop = 0;
    if (has_setup_plane != NULL) *has_setup_plane = 0;

    if (feature == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    status = ProFeatureElemtreeExtract(feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &tree);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    memset(path_items_nested, 0, sizeof(path_items_nested));
    path_items_nested[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
    path_items_nested[0].path_item.elem_id = PRO_E_STD_SECTION;
    path_items_nested[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
    path_items_nested[1].path_item.elem_id = PRO_E_SKETCHER;

    memset(path_items_direct, 0, sizeof(path_items_direct));
    path_items_direct[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
    path_items_direct[0].path_item.elem_id = PRO_E_SKETCHER;

    status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR) status = ProElempathDataSet(sketch_path, path_items_nested, 2);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(tree, sketch_path, &sketch_element);

    if (status == PRO_TK_E_NOT_FOUND)
    {
        status = ProElempathAlloc(&direct_path);
        if (status == PRO_TK_NO_ERROR) status = ProElempathDataSet(direct_path, path_items_direct, 1);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(tree, direct_path, &sketch_element);
    }

    if (status != PRO_TK_NO_ERROR)
    {
        status = PRO_TK_NO_ERROR;
        goto cleanup;
    }

    if (has_sketch != NULL) *has_sketch = 1;

    status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&section);
    if (status != PRO_TK_NO_ERROR || section == NULL)
    {
        status = PRO_TK_NO_ERROR;
        goto cleanup;
    }

    status = ProSectionEntityIdsGet(section, &entity_ids, &local_entity_count);
    if (status == PRO_TK_NO_ERROR)
    {
        if (entity_count != NULL) *entity_count = local_entity_count;
    }
    status = PRO_TK_NO_ERROR;

    if (ProSectionShapeGet(section, &shape) == PRO_TK_NO_ERROR)
    {
        if (is_closed_loop != NULL && shape == PRO_SECSHAPE_1_CLOSED_LOOP)
        {
            *is_closed_loop = 1;
        }
    }

    memset(path_items_setup, 0, sizeof(path_items_setup));
    path_items_setup[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
    path_items_setup[0].path_item.elem_id = PRO_E_STD_SECTION;
    path_items_setup[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
    path_items_setup[1].path_item.elem_id = PRO_E_STD_SEC_SETUP_PLANE;
    status = ProElempathAlloc(&setup_plane_path);
    if (status == PRO_TK_NO_ERROR) status = ProElempathDataSet(setup_plane_path, path_items_setup, 2);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(tree, setup_plane_path, &setup_plane_element);
    if (status == PRO_TK_NO_ERROR && has_setup_plane != NULL)
    {
        *has_setup_plane = 1;
    }
    status = PRO_TK_NO_ERROR;

cleanup:
    if (entity_ids != NULL) ProArrayFree((ProArray *)&entity_ids);
    if (setup_plane_path != NULL) ProElempathFree(&setup_plane_path);
    if (direct_path != NULL) ProElempathFree(&direct_path);
    if (sketch_path != NULL) ProElempathFree(&sketch_path);
    if (tree != NULL) ProElementFree(&tree);
    (void)std_section_element;
    (void)setup_plane_element;
    return status;
}

static const char *CodexFeatureTypeLabel(ProFeattype type)
{
    switch (type)
    {
    case PRO_FEAT_FIRST_FEAT:
        return "first_feat";
    case PRO_FEAT_PROTRUSION:
        return "protrusion";
    case PRO_FEAT_CUT:
        return "cut";
    case PRO_FEAT_HOLE:
        return "hole";
    case PRO_FEAT_ROUND:
        return "round";
    case PRO_FEAT_CHAMFER:
        return "chamfer";
    case PRO_FEAT_CURVE:
        return "curve";
    case PRO_FEAT_DATUM:
        return "datum";
    case PRO_FEAT_CSYS:
        return "csys";
    default:
        return "other";
    }
}

static ProError CodexVisitFeatureMethod(
    ProFeature *feature,
    ProError status,
    ProAppData app_data)
{
    CodexFeatureMethodContext *context = (CodexFeatureMethodContext *)app_data;
    ProBoolean visible = PRO_B_FALSE;
    ProFeatStatus feature_status;
    ProFeattype feature_type;
    char token[64];
    int has_sketch = 0;
    int sketch_entity_count = 0;
    int sketch_closed_loop = 0;
    int has_setup_plane = 0;
    int local_dimension_count = 0;
    int local_dimension_values_count = 0;
    double local_dimension_values[8];
    char parameter_token[256];

    if (status != PRO_TK_NO_ERROR || context == NULL || feature == NULL)
    {
        return status;
    }

    status = ProFeatureVisibilityGet(feature, &visible);
    if (status != PRO_TK_NO_ERROR || visible != PRO_B_TRUE)
    {
        return PRO_TK_NO_ERROR;
    }

    status = ProFeatureStatusGet(feature, &feature_status);
    if (status != PRO_TK_NO_ERROR || feature_status == PRO_FEAT_SUPPRESSED)
    {
        return PRO_TK_NO_ERROR;
    }

    status = ProFeatureTypeGet(feature, &feature_type);
    if (status != PRO_TK_NO_ERROR)
    {
        return PRO_TK_NO_ERROR;
    }

    if (feature_type == PRO_FEAT_CSYS || feature_type == PRO_FEAT_DATUM)
    {
        return PRO_TK_NO_ERROR;
    }

    context->modeling_feature_count++;

    if (context->inferred_feature_chain[0] != '\0')
    {
        CodexAppendText(context->inferred_feature_chain, sizeof(context->inferred_feature_chain), " -> ");
    }

    snprintf(token, sizeof(token), "%s", CodexFeatureTypeLabel(feature_type));
    CodexAppendText(context->inferred_feature_chain, sizeof(context->inferred_feature_chain), token);

    memset(parameter_token, 0, sizeof(parameter_token));
    memset(local_dimension_values, 0, sizeof(local_dimension_values));
    if (CodexCollectFeatureParameterSnapshot(
            feature,
            parameter_token,
            sizeof(parameter_token),
            &local_dimension_count,
            local_dimension_values,
            (int)(sizeof(local_dimension_values) / sizeof(local_dimension_values[0])),
            &local_dimension_values_count) == PRO_TK_NO_ERROR)
    {
        if (context->feature_parameter_chain[0] != '\0')
        {
            CodexAppendText(context->feature_parameter_chain, sizeof(context->feature_parameter_chain), " -> ");
        }
        CodexAppendText(context->feature_parameter_chain, sizeof(context->feature_parameter_chain), parameter_token);
        context->dimension_observed_count += local_dimension_count;

        if ((feature_type == PRO_FEAT_FIRST_FEAT || feature_type == PRO_FEAT_PROTRUSION) &&
            context->base_dims_count == 0 && local_dimension_values_count > 0)
        {
            int n = local_dimension_values_count;
            int i;
            if (n > 3) n = 3;
            context->base_dims_count = n;
            for (i = 0; i < n; ++i) context->base_dims[i] = local_dimension_values[i];
        }
        else if (feature_type == PRO_FEAT_CUT &&
                 context->cut_dims_count == 0 && local_dimension_values_count > 0)
        {
            int n = local_dimension_values_count;
            int i;
            if (n > 3) n = 3;
            context->cut_dims_count = n;
            for (i = 0; i < n; ++i) context->cut_dims[i] = local_dimension_values[i];
        }
        else if (feature_type == PRO_FEAT_HOLE &&
                 context->hole_dims_count == 0 && local_dimension_values_count > 0)
        {
            int n = local_dimension_values_count;
            int i;
            if (n > 2) n = 2;
            context->hole_dims_count = n;
            for (i = 0; i < n; ++i) context->hole_dims[i] = local_dimension_values[i];
        }
        else if (feature_type == PRO_FEAT_ROUND &&
                 context->round_dims_count == 0 && local_dimension_values_count > 0)
        {
            int n = local_dimension_values_count;
            int i;
            if (n > 2) n = 2;
            context->round_dims_count = n;
            for (i = 0; i < n; ++i) context->round_dims[i] = local_dimension_values[i];
        }
    }

    CodexGetFeatureSketchSectionInfo(
        feature,
        &has_sketch,
        &sketch_entity_count,
        &sketch_closed_loop,
        &has_setup_plane);

    if (has_sketch)
    {
        char sketch_token[96];
        context->sketch_feature_count++;
        context->sketch_total_entity_count += sketch_entity_count;
        if (sketch_closed_loop) context->sketch_closed_loop_feature_count++;
        if (has_setup_plane) context->sketch_setup_plane_feature_count++;
        snprintf(
            sketch_token,
            sizeof(sketch_token),
            "[sketch:e=%d;closed=%d;setup=%d]",
            sketch_entity_count,
            sketch_closed_loop,
            has_setup_plane);
        CodexAppendText(context->inferred_feature_chain, sizeof(context->inferred_feature_chain), sketch_token);
    }

    if (feature_type == PRO_FEAT_FIRST_FEAT || feature_type == PRO_FEAT_PROTRUSION)
    {
        context->protrusion_feature_count++;
    }
    else if (feature_type == PRO_FEAT_HOLE)
    {
        context->hole_feature_count++;
    }
    else if (feature_type == PRO_FEAT_ROUND)
    {
        context->round_feature_count++;
    }
    else if (feature_type == PRO_FEAT_CHAMFER)
    {
        context->chamfer_feature_count++;
    }
    else if (feature_type == PRO_FEAT_CUT)
    {
        context->cut_feature_count++;
    }
    else if (feature_type == PRO_FEAT_CURVE)
    {
        context->curve_feature_count++;
    }

    return PRO_TK_NO_ERROR;
}

static ProError CodexVisitFeaturePresence(
    ProFeature *feature,
    ProError status,
    ProAppData app_data)
{
    CodexFeaturePresenceContext *context = (CodexFeaturePresenceContext *)app_data;
    ProBoolean visible = PRO_B_FALSE;
    ProFeattype feature_type;
    ProFeatStatus feature_status;

    if (status != PRO_TK_NO_ERROR || context == NULL || feature == NULL)
    {
        return status;
    }

    status = ProFeatureVisibilityGet(feature, &visible);
    if (status != PRO_TK_NO_ERROR || visible != PRO_B_TRUE)
    {
        return PRO_TK_NO_ERROR;
    }

    status = ProFeatureStatusGet(feature, &feature_status);
    if (status != PRO_TK_NO_ERROR || feature_status == PRO_FEAT_SUPPRESSED)
    {
        return PRO_TK_NO_ERROR;
    }

    status = ProFeatureTypeGet(feature, &feature_type);
    if (status != PRO_TK_NO_ERROR)
    {
        return PRO_TK_NO_ERROR;
    }

    context->public_feature_count++;
    if (feature_type != PRO_FEAT_CSYS)
    {
        context->non_csys_public_feature_count++;
    }

    return PRO_TK_NO_ERROR;
}

static void CodexLogSelectionContext(
    const char *label,
    ProSelection selection,
    ProSolid expected_solid)
{
    ProError status;
    ProModelitem model_item;
    ProMdl owner = NULL;
    ProName owner_name;
    ProName item_name;
    char owner_name_a[PRO_NAME_SIZE] = "";
    char item_name_a[PRO_NAME_SIZE] = "";
    char line[320];

    memset(&model_item, 0, sizeof(model_item));
    status = ProSelectionModelitemGet(selection, &model_item);
    if (status != PRO_TK_NO_ERROR)
    {
        snprintf(line, sizeof(line), "%s_modelitem=%d(%s)", label, status, CodexErrorLabel(status));
        CodexAppendDebugFile(line);
        return;
    }

    status = ProModelitemMdlGet(&model_item, &owner);
    if (status == PRO_TK_NO_ERROR)
    {
        if (ProMdlNameGet(owner, owner_name) == PRO_TK_NO_ERROR)
        {
            ProWstringToString(owner_name_a, owner_name);
        }
    }

    if (ProModelitemNameGet(&model_item, item_name) == PRO_TK_NO_ERROR)
    {
        ProWstringToString(item_name_a, item_name);
    }

    snprintf(
        line,
        sizeof(line),
        "%s_modelitem=id:%d;type:%d;name:%s;owner_match:%d;owner_name:%s",
        label,
        model_item.id,
        model_item.type,
        item_name_a[0] != '\0' ? item_name_a : "(unnamed)",
        owner == (ProMdl)expected_solid ? 1 : 0,
        owner_name_a[0] != '\0' ? owner_name_a : "(unknown)");
    CodexAppendDebugFile(line);
}

static ProError CodexFindAvailablePartName(const char *base_name, char *resolved_name, size_t resolved_size)
{
    ProMdl existing_model = NULL;
    ProMdlName model_name;
    int index;
    ProError status;

    strncpy(resolved_name, base_name, resolved_size - 1);
    resolved_name[resolved_size - 1] = '\0';

    ProStringToWstring(model_name, resolved_name);
    status = ProMdlnameInit(model_name, PRO_MDLFILE_PART, &existing_model);
    if (status == PRO_TK_E_NOT_FOUND)
    {
        return PRO_TK_NO_ERROR;
    }

    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    for (index = 1; index < 1000; index++)
    {
        snprintf(resolved_name, resolved_size, "%s_%02d", base_name, index);
        ProStringToWstring(model_name, resolved_name);
        status = ProMdlnameInit(model_name, PRO_MDLFILE_PART, &existing_model);
        if (status == PRO_TK_E_NOT_FOUND)
        {
            return PRO_TK_NO_ERROR;
        }
        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }
    }

    return PRO_TK_GENERAL_ERROR;
}

static ProError CodexCreatePartFromTemplate(const char *requested_name, ProSolid *solid, char *actual_name, size_t actual_name_size, char *summary, size_t summary_size)
{
    ProMdlName model_name;
    ProError status;
    ProMdl template_model = NULL;
    ProMdl copied_model = NULL;
    ProPath template_path;

    status = CodexFindAvailablePartName(requested_name, actual_name, actual_name_size);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    ProStringToWstring(model_name, actual_name);
    wcsncpy(template_path, CODEX_PART_TEMPLATE, PRO_PATH_SIZE - 1);
    template_path[PRO_PATH_SIZE - 1] = L'\0';

    status = ProMdlFiletypeLoad(template_path, PRO_MDLFILE_UNUSED, PRO_B_FALSE, &template_model);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProMdlnameCopy(template_model, model_name, &copied_model);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    *solid = (ProSolid)copied_model;
    status = ProMdlDisplay(copied_model);
    if (status == PRO_TK_NO_ERROR)
    {
        if (strcmp(actual_name, requested_name) == 0)
        {
            CodexAppendText(summary, summary_size, "part created from template");
        }
        else
        {
            char fragment[160];
            snprintf(fragment, sizeof(fragment), "part created from template as %s", actual_name);
            CodexAppendText(summary, summary_size, fragment);
        }
    }

    return status;
}


/* Split implementation modules: keep one translation unit for low-risk refactoring. */
#include "modules/codex_profiles.inc"
#include "modules/codex_feature_ops.inc"
#include "modules/codex_queue_ui.inc"
