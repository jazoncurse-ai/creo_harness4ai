#include <ProToolkit.h>
#include <windows.h>
#include <ProMdl.h>
#include <ProElement.h>
#include <ProElempath.h>
#include <ProDtmCrv.h>
#include <ProExtrude.h>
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
#include <ProCrvcollection.h>
#include <ProCollect.h>
#include <ProUICmd.h>
#include <ProWindows.h>
#include <ProSurface.h>
#include <ProSurfacedata.h>
#include <ProSolidBody.h>
#include <ProValue.h>
#include <ProDimension.h>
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
    strncat(target, text, target_size - strlen(target) - 1);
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

typedef enum Codex2dBrepEdgeKind
{
    CODEX_2D_BREP_EDGE_LINE = 1
} Codex2dBrepEdgeKind;

typedef struct Codex2dBrepVertex
{
    double x;
    double y;
} Codex2dBrepVertex;

typedef struct Codex2dBrepEdge
{
    Codex2dBrepEdgeKind kind;
    int start_vertex;
    int end_vertex;
} Codex2dBrepEdge;

typedef struct Codex2dBrepLoop
{
    int edge_indices[32];
    int edge_count;
} Codex2dBrepLoop;

typedef struct Codex2dBrepProfile
{
    Codex2dBrepVertex vertices[32];
    int vertex_count;
    Codex2dBrepEdge edges[32];
    int edge_count;
    Codex2dBrepLoop loops[8];
    int loop_count;
} Codex2dBrepProfile;

typedef struct CodexIdIndexMapEntry
{
    char id[32];
    int index;
} CodexIdIndexMapEntry;

static Codex2dBrepProfile g_codex_profile_json_profile;
static int g_codex_profile_json_loaded = 0;

static void Codex2dBrepProfileInit(Codex2dBrepProfile *profile)
{
    if (profile != NULL)
    {
        memset(profile, 0, sizeof(*profile));
    }
}

static void CodexClearLoadedProfileJson(void)
{
    Codex2dBrepProfileInit(&g_codex_profile_json_profile);
    g_codex_profile_json_loaded = 0;
}

static const char *CodexSkipJsonWhitespace(const char *text)
{
    while (text != NULL && *text != '\0' && isspace((unsigned char)*text))
    {
        ++text;
    }
    return text;
}

static int CodexJsonLineExtractQuoted(const char *line, const char *key, char *buffer, size_t buffer_size)
{
    const char *match;
    const char *cursor;
    const char *value_start;
    const char *value_end;
    size_t copy_size;

    if (line == NULL || key == NULL || buffer == NULL || buffer_size == 0)
    {
        return 0;
    }

    match = strstr(line, key);
    if (match == NULL)
    {
        buffer[0] = '\0';
        return 0;
    }

    cursor = strchr(match, ':');
    if (cursor == NULL)
    {
        buffer[0] = '\0';
        return 0;
    }
    cursor = CodexSkipJsonWhitespace(cursor + 1);
    if (cursor == NULL || *cursor != '"')
    {
        buffer[0] = '\0';
        return 0;
    }

    value_start = cursor + 1;
    value_end = strchr(value_start, '"');
    if (value_end == NULL)
    {
        buffer[0] = '\0';
        return 0;
    }

    copy_size = (size_t)(value_end - value_start);
    if (copy_size >= buffer_size)
    {
        copy_size = buffer_size - 1;
    }
    memcpy(buffer, value_start, copy_size);
    buffer[copy_size] = '\0';
    return 1;
}

static int CodexJsonLineExtractDouble(const char *line, const char *key, double *value_out)
{
    const char *match;
    const char *cursor;
    char *end_ptr = NULL;

    if (line == NULL || key == NULL || value_out == NULL)
    {
        return 0;
    }

    match = strstr(line, key);
    if (match == NULL)
    {
        return 0;
    }

    cursor = strchr(match, ':');
    if (cursor == NULL)
    {
        return 0;
    }
    cursor = CodexSkipJsonWhitespace(cursor + 1);
    if (cursor == NULL || *cursor == '\0')
    {
        return 0;
    }

    *value_out = strtod(cursor, &end_ptr);
    return end_ptr != cursor;
}

static const char *CodexJsonFindMatchingBracket(const char *start, char open_ch, char close_ch)
{
    int depth = 0;
    const char *cursor;

    if (start == NULL || *start != open_ch)
    {
        return NULL;
    }

    for (cursor = start; *cursor != '\0'; ++cursor)
    {
        if (*cursor == open_ch)
        {
            ++depth;
        }
        else if (*cursor == close_ch)
        {
            --depth;
            if (depth == 0)
            {
                return cursor;
            }
        }
    }

    return NULL;
}

static const char *CodexJsonFindKeyValueStart(const char *json_text, const char *key)
{
    const char *match;
    const char *cursor;

    if (json_text == NULL || key == NULL)
    {
        return NULL;
    }

    match = strstr(json_text, key);
    if (match == NULL)
    {
        return NULL;
    }

    cursor = strchr(match, ':');
    if (cursor == NULL)
    {
        return NULL;
    }

    return CodexSkipJsonWhitespace(cursor + 1);
}

static char *CodexJsonDupRange(const char *start, const char *end)
{
    char *copy;
    size_t size;

    if (start == NULL || end == NULL || end < start)
    {
        return NULL;
    }

    size = (size_t)(end - start);
    copy = (char *)malloc(size + 1);
    if (copy == NULL)
    {
        return NULL;
    }

    memcpy(copy, start, size);
    copy[size] = '\0';
    return copy;
}

static ProError CodexJsonParseObjectArray(
    const char *array_text,
    ProError (*object_parser)(const char *object_text, void *app_data),
    void *app_data)
{
    const char *cursor;

    if (array_text == NULL || object_parser == NULL || *array_text != '[')
    {
        return PRO_TK_BAD_INPUTS;
    }

    cursor = array_text + 1;
    while (*cursor != '\0')
    {
        const char *object_start;
        const char *object_end;
        char *object_text;
        ProError status;

        cursor = CodexSkipJsonWhitespace(cursor);
        if (*cursor == ']')
        {
            return PRO_TK_NO_ERROR;
        }

        object_start = strchr(cursor, '{');
        if (object_start == NULL)
        {
            break;
        }
        object_end = CodexJsonFindMatchingBracket(object_start, '{', '}');
        if (object_end == NULL)
        {
            return PRO_TK_BAD_INPUTS;
        }

        object_text = CodexJsonDupRange(object_start, object_end + 1);
        if (object_text == NULL)
        {
            return PRO_TK_OUT_OF_MEMORY;
        }

        status = object_parser(object_text, app_data);
        free(object_text);
        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }

        cursor = object_end + 1;
    }

    return PRO_TK_BAD_INPUTS;
}

static int CodexFindIdIndexMap(const CodexIdIndexMapEntry *entries, int entry_count, const char *id)
{
    int i;

    if (entries == NULL || id == NULL || id[0] == '\0')
    {
        return -1;
    }

    for (i = 0; i < entry_count; ++i)
    {
        if (strcmp(entries[i].id, id) == 0)
        {
            return entries[i].index;
        }
    }

    return -1;
}

static ProError CodexParseLoopEdgeIds(
    const char *line,
    Codex2dBrepLoop *loop,
    const CodexIdIndexMapEntry *edge_map,
    int edge_map_count)
{
    const char *cursor;

    if (line == NULL || loop == NULL || edge_map == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    cursor = strstr(line, "\"edge_ids\"");
    if (cursor == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }
    cursor = strchr(cursor, '[');
    if (cursor == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }
    ++cursor;

    while (*cursor != '\0' && *cursor != ']')
    {
        char edge_id[32];
        const char *start_quote;
        const char *end_quote;
        size_t copy_size;
        int edge_index;

        start_quote = strchr(cursor, '"');
        if (start_quote == NULL)
        {
            break;
        }
        end_quote = strchr(start_quote + 1, '"');
        if (end_quote == NULL)
        {
            return PRO_TK_BAD_INPUTS;
        }

        copy_size = (size_t)(end_quote - (start_quote + 1));
        if (copy_size >= sizeof(edge_id))
        {
            copy_size = sizeof(edge_id) - 1;
        }
        memcpy(edge_id, start_quote + 1, copy_size);
        edge_id[copy_size] = '\0';

        edge_index = CodexFindIdIndexMap(edge_map, edge_map_count, edge_id);
        if (edge_index < 0)
        {
            return PRO_TK_BAD_INPUTS;
        }
        if (loop->edge_count >= (int)(sizeof(loop->edge_indices) / sizeof(loop->edge_indices[0])))
        {
            return PRO_TK_OUT_OF_MEMORY;
        }
        loop->edge_indices[loop->edge_count++] = edge_index;
        cursor = end_quote + 1;
    }

    return loop->edge_count > 0 ? PRO_TK_NO_ERROR : PRO_TK_BAD_INPUTS;
}

typedef struct CodexProfileJsonParseContext
{
    Codex2dBrepProfile *profile;
    CodexIdIndexMapEntry *vertex_map;
    int *vertex_map_count;
    CodexIdIndexMapEntry *edge_map;
    int *edge_map_count;
    CodexIdIndexMapEntry *loop_map;
    int *loop_map_count;
} CodexProfileJsonParseContext;

static ProError CodexParseProfileJsonVertexObject(const char *object_text, void *app_data)
{
    CodexProfileJsonParseContext *context = (CodexProfileJsonParseContext *)app_data;
    char id[32];
    double x;
    double y;
    int vertex_index;
    ProError status;

    if (context == NULL ||
        !CodexJsonLineExtractQuoted(object_text, "\"id\"", id, sizeof(id)) ||
        !CodexJsonLineExtractDouble(object_text, "\"x\"", &x) ||
        !CodexJsonLineExtractDouble(object_text, "\"y\"", &y))
    {
        return PRO_TK_BAD_INPUTS;
    }

    status = Codex2dBrepAddVertex(context->profile, x, y, &vertex_index);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    strncpy(context->vertex_map[*context->vertex_map_count].id, id, sizeof(context->vertex_map[*context->vertex_map_count].id) - 1);
    context->vertex_map[*context->vertex_map_count].index = vertex_index;
    ++(*context->vertex_map_count);
    return PRO_TK_NO_ERROR;
}

static ProError CodexParseProfileJsonEdgeObject(const char *object_text, void *app_data)
{
    CodexProfileJsonParseContext *context = (CodexProfileJsonParseContext *)app_data;
    char id[32];
    char kind[16];
    char start_id[32];
    char end_id[32];
    int start_index;
    int end_index;
    int edge_index;
    ProError status;

    if (context == NULL ||
        !CodexJsonLineExtractQuoted(object_text, "\"id\"", id, sizeof(id)) ||
        !CodexJsonLineExtractQuoted(object_text, "\"kind\"", kind, sizeof(kind)) ||
        !CodexJsonLineExtractQuoted(object_text, "\"start\"", start_id, sizeof(start_id)) ||
        !CodexJsonLineExtractQuoted(object_text, "\"end\"", end_id, sizeof(end_id)))
    {
        return PRO_TK_BAD_INPUTS;
    }
    if (_stricmp(kind, "line") != 0)
    {
        return PRO_TK_UNSUPPORTED;
    }

    start_index = CodexFindIdIndexMap(context->vertex_map, *context->vertex_map_count, start_id);
    end_index = CodexFindIdIndexMap(context->vertex_map, *context->vertex_map_count, end_id);
    if (start_index < 0 || end_index < 0)
    {
        return PRO_TK_BAD_INPUTS;
    }

    status = Codex2dBrepAddLineEdge(context->profile, start_index, end_index, &edge_index);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    strncpy(context->edge_map[*context->edge_map_count].id, id, sizeof(context->edge_map[*context->edge_map_count].id) - 1);
    context->edge_map[*context->edge_map_count].index = edge_index;
    ++(*context->edge_map_count);
    return PRO_TK_NO_ERROR;
}

static ProError CodexParseProfileJsonLoopObject(const char *object_text, void *app_data)
{
    CodexProfileJsonParseContext *context = (CodexProfileJsonParseContext *)app_data;
    char id[32];
    Codex2dBrepLoop *loop;
    ProError status;

    if (context == NULL || !CodexJsonLineExtractQuoted(object_text, "\"id\"", id, sizeof(id)))
    {
        return PRO_TK_BAD_INPUTS;
    }
    if (context->profile->loop_count >= (int)(sizeof(context->profile->loops) / sizeof(context->profile->loops[0])))
    {
        return PRO_TK_OUT_OF_MEMORY;
    }

    loop = &context->profile->loops[context->profile->loop_count];
    memset(loop, 0, sizeof(*loop));
    status = CodexParseLoopEdgeIds(object_text, loop, context->edge_map, *context->edge_map_count);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    strncpy(context->loop_map[*context->loop_map_count].id, id, sizeof(context->loop_map[*context->loop_map_count].id) - 1);
    context->loop_map[*context->loop_map_count].index = context->profile->loop_count;
    ++(*context->loop_map_count);
    ++context->profile->loop_count;
    return PRO_TK_NO_ERROR;
}

static ProError CodexLoadProfileJsonFromFile(const char *file_path, char *debug_log, size_t debug_log_size)
{
    FILE *file;
    char *json_text = NULL;
    long file_size = 0;
    char version[32] = "";
    char units[16] = "";
    char outer_loop_id[32] = "";
    Codex2dBrepProfile profile;
    CodexIdIndexMapEntry vertex_map[32];
    CodexIdIndexMapEntry edge_map[32];
    CodexIdIndexMapEntry loop_map[8];
    int vertex_map_count = 0;
    int edge_map_count = 0;
    int loop_map_count = 0;
    ProError status = PRO_TK_NO_ERROR;
    CodexProfileJsonParseContext parse_context;
    const char *vertices_array;
    const char *edges_array;
    const char *loops_array;

    if (file_path == NULL || file_path[0] == '\0')
    {
        return PRO_TK_BAD_INPUTS;
    }

    file = fopen(file_path, "r");
    if (file == NULL)
    {
        if (debug_log != NULL && debug_log_size > 0)
        {
            snprintf(debug_log, debug_log_size, "profile_json_open_failed=%s", file_path);
        }
        return PRO_TK_E_NOT_FOUND;
    }

    Codex2dBrepProfileInit(&profile);
    memset(vertex_map, 0, sizeof(vertex_map));
    memset(edge_map, 0, sizeof(edge_map));
    memset(loop_map, 0, sizeof(loop_map));
    memset(&parse_context, 0, sizeof(parse_context));
    parse_context.profile = &profile;
    parse_context.vertex_map = vertex_map;
    parse_context.vertex_map_count = &vertex_map_count;
    parse_context.edge_map = edge_map;
    parse_context.edge_map_count = &edge_map_count;
    parse_context.loop_map = loop_map;
    parse_context.loop_map_count = &loop_map_count;

    if (fseek(file, 0, SEEK_END) != 0)
    {
        status = PRO_TK_GENERAL_ERROR;
        goto cleanup;
    }
    file_size = ftell(file);
    if (file_size < 0)
    {
        status = PRO_TK_GENERAL_ERROR;
        goto cleanup;
    }
    if (fseek(file, 0, SEEK_SET) != 0)
    {
        status = PRO_TK_GENERAL_ERROR;
        goto cleanup;
    }

    json_text = (char *)malloc((size_t)file_size + 1);
    if (json_text == NULL)
    {
        status = PRO_TK_OUT_OF_MEMORY;
        goto cleanup;
    }
    if (fread(json_text, 1, (size_t)file_size, file) != (size_t)file_size)
    {
        status = PRO_TK_GENERAL_ERROR;
        goto cleanup;
    }
    json_text[file_size] = '\0';

    if (!CodexJsonLineExtractQuoted(json_text, "\"version\"", version, sizeof(version)) ||
        !CodexJsonLineExtractQuoted(json_text, "\"units\"", units, sizeof(units)) ||
        !CodexJsonLineExtractQuoted(json_text, "\"outer_loop\"", outer_loop_id, sizeof(outer_loop_id)))
    {
        status = PRO_TK_BAD_INPUTS;
        goto cleanup;
    }

    vertices_array = CodexJsonFindKeyValueStart(json_text, "\"vertices\"");
    edges_array = CodexJsonFindKeyValueStart(json_text, "\"edges\"");
    loops_array = CodexJsonFindKeyValueStart(json_text, "\"loops\"");
    if (vertices_array == NULL || edges_array == NULL || loops_array == NULL ||
        *vertices_array != '[' || *edges_array != '[' || *loops_array != '[')
    {
        status = PRO_TK_BAD_INPUTS;
        goto cleanup;
    }

    status = CodexJsonParseObjectArray(vertices_array, CodexParseProfileJsonVertexObject, &parse_context);
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = CodexJsonParseObjectArray(edges_array, CodexParseProfileJsonEdgeObject, &parse_context);
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = CodexJsonParseObjectArray(loops_array, CodexParseProfileJsonLoopObject, &parse_context);
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    if (status == PRO_TK_NO_ERROR && strcmp(version, "brep-2d.v1") != 0)
    {
        status = PRO_TK_BAD_INPUTS;
    }
    if (status == PRO_TK_NO_ERROR && strcmp(units, "mm") != 0)
    {
        status = PRO_TK_BAD_INPUTS;
    }
    if (status == PRO_TK_NO_ERROR && profile.vertex_count <= 0)
    {
        status = PRO_TK_BAD_INPUTS;
    }
    if (status == PRO_TK_NO_ERROR && profile.edge_count <= 0)
    {
        status = PRO_TK_BAD_INPUTS;
    }
    if (status == PRO_TK_NO_ERROR && profile.loop_count != 1)
    {
        status = PRO_TK_UNSUPPORTED;
    }
    if (status == PRO_TK_NO_ERROR)
    {
        int outer_loop_index = CodexFindIdIndexMap(loop_map, loop_map_count, outer_loop_id);
        if (outer_loop_index != 0)
        {
            status = PRO_TK_BAD_INPUTS;
        }
    }

    if (status == PRO_TK_NO_ERROR)
    {
        g_codex_profile_json_profile = profile;
        g_codex_profile_json_loaded = 1;
        if (debug_log != NULL && debug_log_size > 0)
        {
            snprintf(
                debug_log,
                debug_log_size,
                "profile_json_loaded=1;vertices=%d;edges=%d;loops=%d",
                profile.vertex_count,
                profile.edge_count,
                profile.loop_count);
        }
        return PRO_TK_NO_ERROR;
    }

cleanup:
    if (file != NULL)
    {
        fclose(file);
    }
    if (json_text != NULL)
    {
        free(json_text);
    }
    CodexClearLoadedProfileJson();
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(
            debug_log,
            debug_log_size,
            "profile_json_load_failed=%d(%s);version=%s;units=%s;vertices=%d;edges=%d;loops=%d;outer=%s",
            status,
            CodexErrorLabel(status),
            version[0] != '\0' ? version : "(missing)",
            units[0] != '\0' ? units : "(missing)",
            profile.vertex_count,
            profile.edge_count,
            profile.loop_count,
            outer_loop_id[0] != '\0' ? outer_loop_id : "(missing)");
    }
    return status;
}

static ProError CodexPopulateProfileJsonSection(ProSection section, double unused_primary, double unused_secondary)
{
    (void)unused_primary;
    (void)unused_secondary;

    if (!g_codex_profile_json_loaded)
    {
        return PRO_TK_BAD_CONTEXT;
    }
    return CodexPopulateSectionFrom2dBrep(section, &g_codex_profile_json_profile, "profile_json");
}

static ProError CodexBuildProfileJsonSection(ProSection *section, double unused_primary, double unused_secondary)
{
    ProError status = ProSection2DAlloc(section);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexPopulateProfileJsonSection(*section, unused_primary, unused_secondary);
    if (status != PRO_TK_NO_ERROR)
    {
        ProSectionFree(section);
    }
    return status;
}

static ProError Codex2dBrepAddVertex(Codex2dBrepProfile *profile, double x, double y, int *vertex_index)
{
    int index;

    if (profile == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }
    if (profile->vertex_count >= (int)(sizeof(profile->vertices) / sizeof(profile->vertices[0])))
    {
        return PRO_TK_OUT_OF_MEMORY;
    }

    index = profile->vertex_count++;
    profile->vertices[index].x = x;
    profile->vertices[index].y = y;
    if (vertex_index != NULL)
    {
        *vertex_index = index;
    }
    return PRO_TK_NO_ERROR;
}

static ProError Codex2dBrepAddLineEdge(Codex2dBrepProfile *profile, int start_vertex, int end_vertex, int *edge_index)
{
    int index;

    if (profile == NULL ||
        start_vertex < 0 ||
        end_vertex < 0 ||
        start_vertex >= profile->vertex_count ||
        end_vertex >= profile->vertex_count)
    {
        return PRO_TK_BAD_INPUTS;
    }
    if (profile->edge_count >= (int)(sizeof(profile->edges) / sizeof(profile->edges[0])))
    {
        return PRO_TK_OUT_OF_MEMORY;
    }

    index = profile->edge_count++;
    profile->edges[index].kind = CODEX_2D_BREP_EDGE_LINE;
    profile->edges[index].start_vertex = start_vertex;
    profile->edges[index].end_vertex = end_vertex;
    if (edge_index != NULL)
    {
        *edge_index = index;
    }
    return PRO_TK_NO_ERROR;
}

static ProError Codex2dBrepAddClosedPolylineLoop(
    Codex2dBrepProfile *profile,
    const Codex2dBrepVertex *points,
    int point_count)
{
    ProError status;
    int vertex_indices[32];
    int point_index;
    int loop_index;

    if (profile == NULL || points == NULL || point_count < 3 || point_count > 32)
    {
        return PRO_TK_BAD_INPUTS;
    }
    if (profile->loop_count >= (int)(sizeof(profile->loops) / sizeof(profile->loops[0])))
    {
        return PRO_TK_OUT_OF_MEMORY;
    }

    loop_index = profile->loop_count++;
    profile->loops[loop_index].edge_count = 0;

    for (point_index = 0; point_index < point_count; ++point_index)
    {
        status = Codex2dBrepAddVertex(profile, points[point_index].x, points[point_index].y, &vertex_indices[point_index]);
        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }
    }

    for (point_index = 0; point_index < point_count; ++point_index)
    {
        int next = (point_index + 1) % point_count;
        int edge_index;
        status = Codex2dBrepAddLineEdge(profile, vertex_indices[point_index], vertex_indices[next], &edge_index);
        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }
        profile->loops[loop_index].edge_indices[profile->loops[loop_index].edge_count++] = edge_index;
    }

    return PRO_TK_NO_ERROR;
}

static ProError CodexPopulateSectionFrom2dBrep(
    ProSection section,
    const Codex2dBrepProfile *profile,
    const char *stage_prefix)
{
    ProError status;
    int loop_index;
    int edge_index;
    char last_step[96] = "";

    if (section == NULL || profile == NULL || stage_prefix == NULL || profile->loop_count <= 0)
    {
        return PRO_TK_BAD_INPUTS;
    }

    for (loop_index = 0; loop_index < profile->loop_count; ++loop_index)
    {
        const Codex2dBrepLoop *loop = &profile->loops[loop_index];
        for (edge_index = 0; edge_index < loop->edge_count; ++edge_index)
        {
            const Codex2dBrepEdge *edge = &profile->edges[loop->edge_indices[edge_index]];
            if (edge->kind == CODEX_2D_BREP_EDGE_LINE)
            {
                Pro2dLinedef line;
                int entity_id = -1;
                const Codex2dBrepVertex *start_vertex = &profile->vertices[edge->start_vertex];
                const Codex2dBrepVertex *end_vertex = &profile->vertices[edge->end_vertex];

                memset(&line, 0, sizeof(line));
                line.type = PRO_2D_LINE;
                line.end1[0] = start_vertex->x;
                line.end1[1] = start_vertex->y;
                line.end2[0] = end_vertex->x;
                line.end2[1] = end_vertex->y;
                status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
                if (status != PRO_TK_NO_ERROR)
                {
                    return status;
                }
            }
            else
            {
                return PRO_TK_NOT_IMPLEMENTED;
            }
        }
    }

    status = ProSectionEpsilonSet(section, 0.1);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    return CodexFinalizeSectionWithTrace(stage_prefix, section, last_step, sizeof(last_step));
}

static ProError CodexPopulateRectangleSection(ProSection section, double length, double width)
{
    ProError status;
    double half_length = length / 2.0;
    double half_width = width / 2.0;
    Codex2dBrepProfile profile;
    Codex2dBrepVertex points[4];

    Codex2dBrepProfileInit(&profile);

    points[0].x = -half_length;
    points[0].y = -half_width;
    points[1].x = half_length;
    points[1].y = -half_width;
    points[2].x = half_length;
    points[2].y = half_width;
    points[3].x = -half_length;
    points[3].y = half_width;

    status = Codex2dBrepAddClosedPolylineLoop(&profile, points, 4);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    return CodexPopulateSectionFrom2dBrep(section, &profile, "rectangle");
}

static ProError CodexBuildRectangleSection(ProSection *section, double length, double width)
{
    ProError status = ProSection2DAlloc(section);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexPopulateRectangleSection(*section, length, width);
    if (status != PRO_TK_NO_ERROR)
    {
        ProSectionFree(section);
    }

    return status;
}

static ProError CodexPopulateRectangleSectionEntities(ProSection section, double length, double width)
{
    ProError status;
    Pro2dLinedef line;
    int entity_id;
    double half_length;
    double half_width;

    if (length <= 0.0 || width <= 0.0)
    {
        return PRO_TK_BAD_INPUTS;
    }

    half_length = length / 2.0;
    half_width = width / 2.0;

    memset(&line, 0, sizeof(line));
    line.type = PRO_2D_LINE;

    line.end1[0] = -half_length;
    line.end1[1] = -half_width;
    line.end2[0] = half_length;
    line.end2[1] = -half_width;
    status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    line.end1[0] = half_length;
    line.end1[1] = -half_width;
    line.end2[0] = half_length;
    line.end2[1] = half_width;
    status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    line.end1[0] = half_length;
    line.end1[1] = half_width;
    line.end2[0] = -half_length;
    line.end2[1] = half_width;
    status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    line.end1[0] = -half_length;
    line.end1[1] = half_width;
    line.end2[0] = -half_length;
    line.end2[1] = -half_width;
    return ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
}

static ProError CodexPopulateRectangleSectionEntitiesAt(
    ProSection section,
    double origin_x,
    double origin_y,
    double length,
    double width)
{
    ProError status;
    Pro2dLinedef line;
    int entity_id;
    double x0 = origin_x;
    double y0 = origin_y;
    double x1 = origin_x + length;
    double y1 = origin_y + width;

    if (length <= 0.0 || width <= 0.0)
    {
        return PRO_TK_BAD_INPUTS;
    }

    memset(&line, 0, sizeof(line));
    line.type = PRO_2D_LINE;

    line.end1[0] = x0;
    line.end1[1] = y0;
    line.end2[0] = x1;
    line.end2[1] = y0;
    status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
    if (status != PRO_TK_NO_ERROR) return status;

    line.end1[0] = x1;
    line.end1[1] = y0;
    line.end2[0] = x1;
    line.end2[1] = y1;
    status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
    if (status != PRO_TK_NO_ERROR) return status;

    line.end1[0] = x1;
    line.end1[1] = y1;
    line.end2[0] = x0;
    line.end2[1] = y1;
    status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
    if (status != PRO_TK_NO_ERROR) return status;

    line.end1[0] = x0;
    line.end1[1] = y1;
    line.end2[0] = x0;
    line.end2[1] = y0;
    return ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
}

static ProError CodexPopulateHexagonSection(ProSection section, double size, double unused_value)
{
    ProError status;
    double radius;
    Codex2dBrepProfile profile;
    Codex2dBrepVertex points[6];

    (void)unused_value;
    if (size <= 0.0)
    {
        return PRO_TK_BAD_INPUTS;
    }

    radius = size / 2.0;
    Codex2dBrepProfileInit(&profile);
    points[0].x = radius;
    points[0].y = 0.0;
    points[1].x = radius / 2.0;
    points[1].y = radius * 0.8660254037844386;
    points[2].x = -radius / 2.0;
    points[2].y = radius * 0.8660254037844386;
    points[3].x = -radius;
    points[3].y = 0.0;
    points[4].x = -radius / 2.0;
    points[4].y = -radius * 0.8660254037844386;
    points[5].x = radius / 2.0;
    points[5].y = -radius * 0.8660254037844386;

    status = Codex2dBrepAddClosedPolylineLoop(&profile, points, 6);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    return CodexPopulateSectionFrom2dBrep(section, &profile, "polygon");
}

static ProError CodexPopulateLSection(ProSection section, double length, double width)
{
    ProError status;
    double half_length;
    double half_width;
    double leg;
    Codex2dBrepProfile profile;
    Codex2dBrepVertex points[6];

    if (length <= 0.0 || width <= 0.0)
    {
        return PRO_TK_BAD_INPUTS;
    }

    half_length = length / 2.0;
    half_width = width / 2.0;
    leg = (length < width ? length : width) * 0.35;
    if (leg <= 0.0)
    {
        return PRO_TK_BAD_INPUTS;
    }

    Codex2dBrepProfileInit(&profile);
    points[0].x = -half_length;
    points[0].y = -half_width;
    points[1].x = half_length;
    points[1].y = -half_width;
    points[2].x = half_length;
    points[2].y = -half_width + leg;
    points[3].x = -half_length + leg;
    points[3].y = -half_width + leg;
    points[4].x = -half_length + leg;
    points[4].y = half_width;
    points[5].x = -half_length;
    points[5].y = half_width;

    status = Codex2dBrepAddClosedPolylineLoop(&profile, points, 6);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    return CodexPopulateSectionFrom2dBrep(section, &profile, "polygon");
}

static ProError CodexBuildHexagonSection(ProSection *section, double size, double unused_value)
{
    ProError status = ProSection2DAlloc(section);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexPopulateHexagonSection(*section, size, unused_value);
    if (status != PRO_TK_NO_ERROR)
    {
        ProSectionFree(section);
    }

    return status;
}

static ProError CodexBuildLSection(ProSection *section, double length, double width)
{
    ProError status = ProSection2DAlloc(section);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexPopulateLSection(*section, length, width);
    if (status != PRO_TK_NO_ERROR)
    {
        ProSectionFree(section);
    }

    return status;
}

static ProError CodexComputeSectionAnchorFromSketchRef(
    ProSection section,
    ProSelection sketch_plane_sel,
    double *anchor_x,
    double *anchor_y)
{
    ProError status;
    ProMatrix section_location;
    ProUvParam sketch_uv;
    ProModelitem sketch_item;
    ProSurface sketch_surface;
    ProPoint3d sketch_xyz;
    ProVector d1[2];
    ProVector d2[2];
    ProVector norm;
    double delta[3];
    double local_x;
    double local_y;

    if (anchor_x == NULL || anchor_y == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *anchor_x = 0.0;
    *anchor_y = 0.0;

    status = ProSectionLocationGet(section, section_location);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSelectionUvParamGet(sketch_plane_sel, sketch_uv);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSelectionModelitemGet(sketch_plane_sel, &sketch_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProGeomitemToSurface((ProGeomitem *)&sketch_item, &sketch_surface);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSurfaceXyzdataEval(sketch_surface, sketch_uv, sketch_xyz, d1, d2, norm);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    delta[0] = sketch_xyz[0] - section_location[3][0];
    delta[1] = sketch_xyz[1] - section_location[3][1];
    delta[2] = sketch_xyz[2] - section_location[3][2];

    local_x = delta[0] * section_location[0][0] +
              delta[1] * section_location[0][1] +
              delta[2] * section_location[0][2];
    local_y = delta[0] * section_location[1][0] +
              delta[1] * section_location[1][1] +
              delta[2] * section_location[1][2];

    *anchor_x = fabs(local_x);
    *anchor_y = fabs(local_y);
    return PRO_TK_NO_ERROR;
}

static ProError CodexFinalizeSectionWithTrace(
    const char *stage_prefix,
    ProSection section,
    char *last_step,
    size_t last_step_size)
{
    ProError status;
    ProWSecerror sec_errors = NULL;
    ProSectionShape shape = PRO_SECSHAPE_EMPTY;
    ProIntlist entity_ids = NULL;
    int entity_count = 0;
    ProMatrix section_location;
    char stage_name[96];
    char detail_line[192];

    status = ProSectionEntityIdsGet(section, &entity_ids, &entity_count);
    snprintf(stage_name, sizeof(stage_name), "%s_pre_autodim_entities", stage_prefix);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status == PRO_TK_NO_ERROR)
    {
        snprintf(detail_line, sizeof(detail_line), "%s_pre_autodim_entity_count=%d", stage_prefix, entity_count);
        CodexAppendDebugFile(detail_line);
    }

    status = ProSectionLocationGet(section, section_location);
    snprintf(stage_name, sizeof(stage_name), "%s_section_location", stage_prefix);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);

    snprintf(stage_name, sizeof(stage_name), "%s_set_section_epsilon", stage_prefix);
    status = ProSectionEpsilonSet(section, 0.1);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        if (entity_ids != NULL) ProArrayFree((ProArray *)&entity_ids);
        return status;
    }

    status = ProSecerrorAlloc(&sec_errors);
    if (status != PRO_TK_NO_ERROR)
    {
        snprintf(stage_name, sizeof(stage_name), "%s_alloc_sec_errors", stage_prefix);
        CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
        if (entity_ids != NULL) ProArrayFree((ProArray *)&entity_ids);
        return status;
    }
    snprintf(stage_name, sizeof(stage_name), "%s_alloc_sec_errors", stage_prefix);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);

    snprintf(stage_name, sizeof(stage_name), "%s_autodim_section", stage_prefix);
    status = ProSectionAutodim(section, &sec_errors);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexLogSectionErrors(stage_prefix, "autodim", sec_errors);
        if (stage_prefix != NULL && strcmp(stage_prefix, "second_staged") == 0)
        {
            CodexAppendDebugFile("second_staged_autodim_nonfatal=1");
            ProSecerrorFree(&sec_errors);
            sec_errors = NULL;
            status = ProSecerrorAlloc(&sec_errors);
            CodexDebugStepStatusLine("second_staged_realloc_sec_errors", status, last_step, last_step_size);
            if (status != PRO_TK_NO_ERROR)
            {
                if (entity_ids != NULL) ProArrayFree((ProArray *)&entity_ids);
                return status;
            }
        }
        else
        {
            ProSecerrorFree(&sec_errors);
            if (entity_ids != NULL) ProArrayFree((ProArray *)&entity_ids);
            return status;
        }
    }

    ProSecerrorFree(&sec_errors);
    sec_errors = NULL;
    status = ProSecerrorAlloc(&sec_errors);
    snprintf(stage_name, sizeof(stage_name), "%s_realloc_sec_errors", stage_prefix);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        if (entity_ids != NULL) ProArrayFree((ProArray *)&entity_ids);
        return status;
    }

    snprintf(stage_name, sizeof(stage_name), "%s_regenerate_section", stage_prefix);
    status = ProSectionRegenerate(section, &sec_errors);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexLogSectionErrors(stage_prefix, "regenerate", sec_errors);
    }
    ProSecerrorFree(&sec_errors);
    if (status != PRO_TK_NO_ERROR)
    {
        if (entity_ids != NULL) ProArrayFree((ProArray *)&entity_ids);
        return status;
    }

    status = ProSectionShapeGet(section, &shape);
    snprintf(stage_name, sizeof(stage_name), "%s_validate_shape", stage_prefix);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    if (shape != PRO_SECSHAPE_1_CLOSED_LOOP)
    {
        snprintf(detail_line, sizeof(detail_line), "%s_validate_shape_result=NOT_1_CLOSED_LOOP", stage_prefix);
        CodexAppendDebugFile(detail_line);
        if (entity_ids != NULL) ProArrayFree((ProArray *)&entity_ids);
        return PRO_TK_GENERAL_ERROR;
    }

    snprintf(detail_line, sizeof(detail_line), "%s_validate_shape_result=1_CLOSED_LOOP", stage_prefix);
    CodexAppendDebugFile(detail_line);
    if (entity_ids != NULL) ProArrayFree((ProArray *)&entity_ids);
    return PRO_TK_NO_ERROR;
}

static void CodexLogSectionErrors(
    const char *stage_prefix,
    const char *phase,
    ProWSecerror sec_errors)
{
    ProError status;
    int error_count = 0;
    int index;
    char line[256];

    if (stage_prefix == NULL || phase == NULL || sec_errors == NULL)
    {
        return;
    }

    status = ProSecerrorCount(&sec_errors, &error_count);
    snprintf(
        line,
        sizeof(line),
        "%s_%s_error_count=%d(%s);count=%d",
        stage_prefix,
        phase,
        status,
        CodexErrorLabel(status),
        error_count);
    CodexAppendDebugFile(line);
    if (status != PRO_TK_NO_ERROR)
    {
        return;
    }

    for (index = 0; index < error_count && index < 3; ++index)
    {
        ProMsg wmsg;
        char msg_a[PRO_PATH_SIZE] = "";

        status = ProSecerrorMsgGet(sec_errors, index, wmsg);
        if (status == PRO_TK_NO_ERROR)
        {
            ProWstringToString(msg_a, wmsg);
        }
        snprintf(
            line,
            sizeof(line),
            "%s_%s_error_%d=%d(%s);msg=%s",
            stage_prefix,
            phase,
            index,
            status,
            CodexErrorLabel(status),
            msg_a[0] != '\0' ? msg_a : "(empty)");
        CodexAppendDebugFile(line);
    }
}

static void CodexComputeBracketSecondaryProfile(
    double length,
    double width,
    double height,
    double *rect_length,
    double *rect_width,
    double *depth_value)
{
    double local_rect_length = 20.0;
    double local_rect_width = 12.0;
    double local_depth = 8.0;

    if (height > 0.0)
    {
        local_depth = height / 3.0;
        if (local_depth < 4.0)
        {
            local_depth = 4.0;
        }
    }
    if (length > 0.0)
    {
        local_rect_length = length / 5.0;
        if (local_rect_length < 10.0)
        {
            local_rect_length = 10.0;
        }
    }
    if (width > 0.0)
    {
        local_rect_width = width / 5.0;
        if (local_rect_width < 6.0)
        {
            local_rect_width = 6.0;
        }
    }

    if (rect_length != NULL) *rect_length = local_rect_length;
    if (rect_width != NULL) *rect_width = local_rect_width;
    if (depth_value != NULL) *depth_value = local_depth;
}

static void CodexComputePhoneCameraIslandProfile(
    double phone_length,
    double phone_width,
    double camera_length,
    double camera_width,
    double camera_height,
    double *origin_x,
    double *origin_y,
    double *rect_length,
    double *rect_width,
    double *depth_value)
{
    double local_phone_length = phone_length > 0.0 ? phone_length : 152.0;
    double local_phone_width = phone_width > 0.0 ? phone_width : 72.0;
    double local_rect_length = camera_length > 0.0 ? camera_length : 24.0;
    double local_rect_width = camera_width > 0.0 ? camera_width : 18.0;
    double local_depth = camera_height > 0.0 ? camera_height : 2.0;
    double inset_x = 8.0;
    double inset_y = 8.0;

    if (local_rect_length > local_phone_length / 2.5)
    {
        local_rect_length = local_phone_length / 2.5;
    }
    if (local_rect_width > local_phone_width / 2.5)
    {
        local_rect_width = local_phone_width / 2.5;
    }
    if (local_depth < 1.0)
    {
        local_depth = 1.0;
    }

    if (origin_x != NULL) *origin_x = (-local_phone_length / 2.0) + inset_x;
    if (origin_y != NULL) *origin_y = (local_phone_width / 2.0) - local_rect_width - inset_y;
    if (rect_length != NULL) *rect_length = local_rect_length;
    if (rect_width != NULL) *rect_width = local_rect_width;
    if (depth_value != NULL) *depth_value = local_depth;
}

static ProError CodexFeatureToSelection(
    ProFeature *feature,
    ProSelection *selection)
{
    ProError status;

    if (feature == NULL || selection == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *selection = NULL;
    status = ProFeatureSelectionGet(feature, selection);
    if (status == PRO_TK_NO_ERROR)
    {
        return status;
    }

    return ProSelectionAlloc(NULL, (ProModelitem *)feature, selection);
}

static ProError CodexCreateExternalSketchProtrusion(
    ProSolid solid,
    ProFeature *sketch_feature,
    double depth_value,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection sketch_feature_sel = NULL;
    ProReference external_sketch_ref = NULL;
    ProModelitem model_item;
    ProFeature protrusion_feature;
    ProFeatureCreateOptions *opts = NULL;
    ProElement root = NULL;
    ProElement e_feature_type = NULL;
    ProElement e_feature_form = NULL;
    ProElement e_solid_type = NULL;
    ProElement e_remove_material = NULL;
    ProElement e_feat_form_is_thin = NULL;
    ProElement e_std_matrlside = NULL;
    ProElement e_std_direction = NULL;
    ProElement e_std_ext_depth = NULL;
    ProElement e_ext_depth_from = NULL;
    ProElement e_ext_depth_from_type = NULL;
    ProElement e_ext_depth_to = NULL;
    ProElement e_ext_depth_to_type = NULL;
    ProElement e_ext_depth_to_value = NULL;
    ProElement e_std_section = NULL;
    ProElement e_sec_use_sketch = NULL;
    char last_step[192] = "";

    memset(&errors, 0, sizeof(errors));
    memset(&protrusion_feature, 0, sizeof(protrusion_feature));
    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }

    CodexAppendDebugFile("mode=official_external_sketch_protrusion");

    status = CodexFeatureToSelection(sketch_feature, &sketch_feature_sel);
    CodexDebugStepStatusLine("second_extsketch_feature_selection", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(sketch_feature_sel, &external_sketch_ref);
    CodexDebugStepStatusLine("second_extsketch_feature_reference", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    CodexDebugStepStatusLine("second_extsketch_prepare_model_sel", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    CodexDebugStepStatusLine("second_extsketch_alloc_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TYPE, &e_feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_feature_type, PRO_FEAT_PROTRUSION);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_type);
    CodexDebugStepStatusLine("second_extsketch_set_feature_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_FORM, &e_feature_form);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_feature_form, PRO_EXTRUDE);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_form);
    CodexDebugStepStatusLine("second_extsketch_set_feature_form", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_EXT_SURF_CUT_SOLID_TYPE, &e_solid_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_solid_type, PRO_EXT_FEAT_TYPE_SOLID);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_solid_type);
    CodexDebugStepStatusLine("second_extsketch_set_solid_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_REMOVE_MATERIAL, &e_remove_material);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_remove_material, PRO_EXT_MATERIAL_ADD);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_remove_material);
    CodexDebugStepStatusLine("second_extsketch_set_remove_material", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEAT_FORM_IS_THIN, &e_feat_form_is_thin);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_feat_form_is_thin, PRO_EXT_FEAT_FORM_NO_THIN);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feat_form_is_thin);
    CodexDebugStepStatusLine("second_extsketch_set_thin_form", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_EXT_DEPTH, &e_std_ext_depth);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_ext_depth);
    CodexDebugStepStatusLine("second_extsketch_add_depth_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM, &e_ext_depth_from);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_ext_depth, NULL, e_ext_depth_from);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM_TYPE, &e_ext_depth_from_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_ext_depth_from_type, PRO_EXT_DEPTH_FROM_NONE);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_from, NULL, e_ext_depth_from_type);
    CodexDebugStepStatusLine("second_extsketch_set_depth_from", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_EXT_DEPTH_TO, &e_ext_depth_to);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_ext_depth, NULL, e_ext_depth_to);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_TO_TYPE, &e_ext_depth_to_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_ext_depth_to_type, PRO_EXT_DEPTH_TO_BLIND);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_to, NULL, e_ext_depth_to_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_TO_VALUE, &e_ext_depth_to_value);
    if (status == PRO_TK_NO_ERROR) status = ProElementDoubleSet(e_ext_depth_to_value, depth_value);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_to, NULL, e_ext_depth_to_value);
    CodexDebugStepStatusLine("second_extsketch_set_depth_to", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_SECTION, &e_std_section);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_section);
    CodexDebugStepStatusLine("second_extsketch_add_std_section", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_SEC_USE_SKETCH, &e_sec_use_sketch);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(e_sec_use_sketch, external_sketch_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_section, NULL, e_sec_use_sketch);
    CodexDebugStepStatusLine("second_extsketch_link_external_sketch", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
    CodexDebugStepStatusLine("second_extsketch_prepare_opts", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &protrusion_feature, &errors);
    CodexDebugStepStatusLine("second_extsketch_create_attempt", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("second_extsketch_feature_created=1");
    }

cleanup:
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", last_step[0] != '\0' ? last_step : "; no debug generated");
    }
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (root != NULL) ProElementFree(&root);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    if (sketch_feature_sel != NULL) ProSelectionFree(&sketch_feature_sel);
    return status;
}

static ProError CodexCreateExternalSketchCut(
    ProSolid solid,
    ProFeature *sketch_feature,
    double depth_value,
    int std_direction_value,
    int material_side_value,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection sketch_feature_sel = NULL;
    ProReference external_sketch_ref = NULL;
    ProModelitem model_item;
    ProFeature cut_feature;
    ProFeatureCreateOptions *opts = NULL;
    ProElement root = NULL;
    ProElement e_feature_type = NULL;
    ProElement e_feature_form = NULL;
    ProElement e_solid_type = NULL;
    ProElement e_remove_material = NULL;
    ProElement e_feat_form_is_thin = NULL;
    ProElement e_std_ext_depth = NULL;
    ProElement e_ext_depth_from = NULL;
    ProElement e_ext_depth_from_type = NULL;
    ProElement e_ext_depth_to = NULL;
    ProElement e_ext_depth_to_type = NULL;
    ProElement e_ext_depth_to_value = NULL;
    ProElement e_std_matrlside = NULL;
    ProElement e_std_direction = NULL;
    ProElement e_std_section = NULL;
    ProElement e_sec_use_sketch = NULL;
    char last_step[192] = "";

    memset(&errors, 0, sizeof(errors));
    memset(&cut_feature, 0, sizeof(cut_feature));
    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }

    CodexAppendDebugFile("mode=official_external_sketch_cut");

    status = CodexFeatureToSelection(sketch_feature, &sketch_feature_sel);
    CodexDebugStepStatusLine("slot_extsketch_feature_selection", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(sketch_feature_sel, &external_sketch_ref);
    CodexDebugStepStatusLine("slot_extsketch_feature_reference", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    CodexDebugStepStatusLine("slot_extsketch_prepare_model_sel", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    CodexDebugStepStatusLine("slot_extsketch_alloc_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TYPE, &e_feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_feature_type, PRO_FEAT_PROTRUSION);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_type);
    CodexDebugStepStatusLine("slot_extsketch_set_feature_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_FORM, &e_feature_form);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_feature_form, PRO_EXTRUDE);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_form);
    CodexDebugStepStatusLine("slot_extsketch_set_feature_form", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_EXT_SURF_CUT_SOLID_TYPE, &e_solid_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_solid_type, PRO_EXT_FEAT_TYPE_SOLID);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_solid_type);
    CodexDebugStepStatusLine("slot_extsketch_set_solid_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_REMOVE_MATERIAL, &e_remove_material);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_remove_material, PRO_EXT_MATERIAL_REMOVE);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_remove_material);
    CodexDebugStepStatusLine("slot_extsketch_set_remove_material", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEAT_FORM_IS_THIN, &e_feat_form_is_thin);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_feat_form_is_thin, PRO_EXT_FEAT_FORM_NO_THIN);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feat_form_is_thin);
    CodexDebugStepStatusLine("slot_extsketch_set_thin_form", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_EXT_DEPTH, &e_std_ext_depth);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_ext_depth);
    CodexDebugStepStatusLine("slot_extsketch_add_depth_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM, &e_ext_depth_from);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_ext_depth, NULL, e_ext_depth_from);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM_TYPE, &e_ext_depth_from_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_ext_depth_from_type, PRO_EXT_DEPTH_FROM_NONE);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_from, NULL, e_ext_depth_from_type);
    CodexDebugStepStatusLine("slot_extsketch_set_depth_from", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_EXT_DEPTH_TO, &e_ext_depth_to);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_ext_depth, NULL, e_ext_depth_to);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_TO_TYPE, &e_ext_depth_to_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_ext_depth_to_type, PRO_EXT_DEPTH_TO_BLIND);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_to, NULL, e_ext_depth_to_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_TO_VALUE, &e_ext_depth_to_value);
    if (status == PRO_TK_NO_ERROR) status = ProElementDoubleSet(e_ext_depth_to_value, depth_value);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_to, NULL, e_ext_depth_to_value);
    CodexDebugStepStatusLine("slot_extsketch_set_depth_to", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_SECTION, &e_std_section);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_section);
    CodexDebugStepStatusLine("slot_extsketch_add_std_section", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_SEC_USE_SKETCH, &e_sec_use_sketch);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(e_sec_use_sketch, external_sketch_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_section, NULL, e_sec_use_sketch);
    CodexDebugStepStatusLine("slot_extsketch_link_external_sketch", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_DIRECTION, &e_std_direction);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_std_direction, std_direction_value);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_direction);
    CodexDebugStepStatusLine("slot_extsketch_set_std_direction", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_MATRLSIDE, &e_std_matrlside);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_std_matrlside, material_side_value);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_matrlside);
    CodexDebugStepStatusLine("slot_extsketch_set_std_matrlside", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
    CodexDebugStepStatusLine("slot_extsketch_prepare_opts", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &cut_feature, &errors);
    CodexDebugStepStatusLine("slot_extsketch_create_attempt", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("slot_extsketch_feature_created=1");
    }

cleanup:
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", last_step[0] != '\0' ? last_step : "; no debug generated");
    }
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (root != NULL) ProElementFree(&root);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    if (sketch_feature_sel != NULL) ProSelectionFree(&sketch_feature_sel);
    return status;
}

static ProError CodexCreateCenteredThroughHole(
    ProSolid solid,
    double diameter,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection prim_sel = NULL;
    ProSelection ref1_sel = NULL;
    ProSelection ref2_sel = NULL;
    ProReference prim_ref = NULL;
    ProReference ref1 = NULL;
    ProReference ref2 = NULL;
    ProModelitem model_item;
    ProFeature created_feature;
    ProFeatureCreateOptions *opts = NULL;
    ProElement feat_tree = NULL;
    ProElement elem_feattype = NULL;
    ProElement elem_featform = NULL;
    ProElement elem_hle_com = NULL;
    ProElement elem_hle_type_new = NULL;
    ProElement elem_diameter = NULL;
    ProElement elem_hole_std_depth = NULL;
    ProElement elem_hole_depth_to = NULL;
    ProElement elem_hole_depth_to_type = NULL;
    ProElement elem_hole_depth_from = NULL;
    ProElement elem_hole_depth_from_type = NULL;
    ProElement elem_hle_placement = NULL;
    ProElement elem_hle_prim_ref = NULL;
    ProElement elem_hle_pl_type = NULL;
    ProElement elem_hle_dim_ref1 = NULL;
    ProElement elem_hle_dim_dist1 = NULL;
    ProElement elem_hle_dim_ref2 = NULL;
    ProElement elem_hle_dim_dist2 = NULL;
    char last_step[192] = "";

    memset(&errors, 0, sizeof(errors));
    memset(&created_feature, 0, sizeof(created_feature));
    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }

    CodexAppendDebugFile("mode=official_centered_through_hole");

    status = CodexFindNamedSurfaceSelection(solid, L"TOP", &prim_sel);
    CodexDebugStepStatusLine("through_hole_find_prim_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFindNamedSurfaceSelection(solid, L"RIGHT", &ref1_sel);
    CodexDebugStepStatusLine("through_hole_find_dim_ref1", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFindNamedSurfaceSelection(solid, L"FRONT", &ref2_sel);
    CodexDebugStepStatusLine("through_hole_find_dim_ref2", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(prim_sel, &prim_ref);
    CodexDebugStepStatusLine("through_hole_prim_to_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(ref1_sel, &ref1);
    CodexDebugStepStatusLine("through_hole_dim1_to_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(ref2_sel, &ref2);
    CodexDebugStepStatusLine("through_hole_dim2_to_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &feat_tree);
    CodexDebugStepStatusLine("through_hole_alloc_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TYPE, &elem_feattype);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(elem_feattype, PRO_FEAT_HOLE);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(feat_tree, NULL, elem_feattype);
    CodexDebugStepStatusLine("through_hole_set_feature_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_FORM, &elem_featform);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(elem_featform, PRO_HLE_TYPE_STRAIGHT);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(feat_tree, NULL, elem_featform);
    CodexDebugStepStatusLine("through_hole_set_feature_form", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_HLE_COM, &elem_hle_com);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(feat_tree, NULL, elem_hle_com);
    CodexDebugStepStatusLine("through_hole_add_common", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_HLE_TYPE_NEW, &elem_hle_type_new);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(elem_hle_type_new, PRO_HLE_NEW_TYPE_STRAIGHT);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hle_com, NULL, elem_hle_type_new);
    CodexDebugStepStatusLine("through_hole_set_new_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_DIAMETER, &elem_diameter);
    if (status == PRO_TK_NO_ERROR) status = ProElementDoubleSet(elem_diameter, diameter);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hle_com, NULL, elem_diameter);
    CodexDebugStepStatusLine("through_hole_set_diameter", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_HOLE_STD_DEPTH, &elem_hole_std_depth);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hle_com, NULL, elem_hole_std_depth);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HOLE_DEPTH_TO, &elem_hole_depth_to);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hole_std_depth, NULL, elem_hole_depth_to);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HOLE_DEPTH_TO_TYPE, &elem_hole_depth_to_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(elem_hole_depth_to_type, PRO_HLE_STRGHT_THRU_ALL_DEPTH);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hole_depth_to, NULL, elem_hole_depth_to_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HOLE_DEPTH_FROM, &elem_hole_depth_from);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hole_std_depth, NULL, elem_hole_depth_from);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HOLE_DEPTH_FROM_TYPE, &elem_hole_depth_from_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(elem_hole_depth_from_type, PRO_HLE_STRGHT_NONE_DEPTH);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hole_depth_from, NULL, elem_hole_depth_from_type);
    CodexDebugStepStatusLine("through_hole_set_depth", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_HLE_PLACEMENT, &elem_hle_placement);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(feat_tree, NULL, elem_hle_placement);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HLE_PRIM_REF, &elem_hle_prim_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(elem_hle_prim_ref, prim_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hle_placement, NULL, elem_hle_prim_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HLE_PL_TYPE, &elem_hle_pl_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(elem_hle_pl_type, PRO_HLE_PL_TYPE_LIN);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hle_placement, NULL, elem_hle_pl_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HLE_DIM_REF1, &elem_hle_dim_ref1);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(elem_hle_dim_ref1, ref1);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hle_placement, NULL, elem_hle_dim_ref1);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HLE_DIM_DIST1, &elem_hle_dim_dist1);
    if (status == PRO_TK_NO_ERROR) status = ProElementDoubleSet(elem_hle_dim_dist1, 0.0);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hle_placement, NULL, elem_hle_dim_dist1);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HLE_DIM_REF2, &elem_hle_dim_ref2);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(elem_hle_dim_ref2, ref2);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hle_placement, NULL, elem_hle_dim_ref2);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_HLE_DIM_DIST2, &elem_hle_dim_dist2);
    if (status == PRO_TK_NO_ERROR) status = ProElementDoubleSet(elem_hle_dim_dist2, 0.0);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_hle_placement, NULL, elem_hle_dim_dist2);
    CodexDebugStepStatusLine("through_hole_set_placement", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
    CodexDebugStepStatusLine("through_hole_prepare_create", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureWithoptionsCreate(model_sel, feat_tree, opts, PRO_REGEN_NO_FLAGS, &created_feature, &errors);
    CodexDebugStepStatusLine("through_hole_create_attempt", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("through_hole_feature_created=1");
    }

cleanup:
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", last_step[0] != '\0' ? last_step : "; no debug generated");
    }
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (feat_tree != NULL) ProElementFree(&feat_tree);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    if (prim_sel != NULL) ProSelectionFree(&prim_sel);
    if (ref1_sel != NULL) ProSelectionFree(&ref1_sel);
    if (ref2_sel != NULL) ProSelectionFree(&ref2_sel);
    return status;
}

static ProError CodexCreateCenteredSlotCut(
    ProSolid solid,
    double slot_length,
    double slot_width,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProSelection place_plane_tree_sel = NULL;
    ProSelection orient_plane_tree_sel = NULL;
    ProSelection proj_place_plane_sel = NULL;
    ProSelection datum_proj_refs[2] = {NULL, NULL};
    ProSelection proj_edge_refs[2] = {NULL, NULL};
    ProSurface place_plane_surface = NULL;
    ProSurface orient_plane_surface = NULL;
    ProSurface proj_place_plane_surface = NULL;
    ProMdl current_model = NULL;
    ProReference sketch_plane_ref = NULL;
    ProReference orient_plane_ref = NULL;
    ProModelitem model_item;
    ProFeature feature;
    ProFeatureCreateOptions *opts = NULL;
    ProFeatureCreateOptions *redefine_opts = NULL;
    ProElement root = NULL;
    ProElement feature_type = NULL;
    ProElement curve_type = NULL;
    ProElement std_section = NULL;
    ProElement setup_plane = NULL;
    ProElement sec_plane = NULL;
    ProElement view_dir_elem = NULL;
    ProElement orient_dir_elem = NULL;
    ProElement orient_ref = NULL;
    ProElement created_elemtree = NULL;
    ProElement sketch_element = NULL;
    ProSection cur_sec = NULL;
    ProAsmcomppath comp_path;
    ProElempath sketch_path = NULL;
    ProElempathItem path_items_nested[2];
    char last_step[192] = "";
    double rect_length = slot_length > 0.0 ? slot_length : 30.0;
    double rect_width = slot_width > 0.0 ? slot_width : 10.0;
    double depth_value = 1000.0;
    int projected_ref_ids[2] = {-1, -1};
    int orient_dir = PRO_SEC_ORIENT_DIR_UP;
    int view_dir = PRO_SEC_VIEW_DIR_SIDE_ONE;
    ProErrorlist cut_errors;
    char cut_debug[256] = "";

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&comp_path, 0, sizeof(comp_path));
    memset(&cut_errors, 0, sizeof(cut_errors));
    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }

    CodexAppendDebugFile("mode=official_centered_slot_cut");

    status = CodexFindLargestPlanarSurfaceAndEdges(solid, &proj_place_plane_sel, &proj_edge_refs[0], &proj_edge_refs[1]);
    CodexDebugStepStatusLine("slot_find_largest_body_plane", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindProjectionSurfaceAndEdges(solid, &proj_place_plane_sel, &proj_edge_refs[0], &proj_edge_refs[1]);
    }
    CodexDebugStepStatusLine("slot_find_projection_refs", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindProjectionEdgesAcrossSolid(solid, &proj_edge_refs[0], &proj_edge_refs[1]);
        CodexDebugStepStatusLine("slot_find_projection_refs_global", status, last_step, sizeof(last_step));
    }
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindNamedSurfaceSelection(solid, L"TOP", &datum_proj_refs[0]);
        CodexDebugStepStatusLine("slot_find_datum_proj_ref0", status, last_step, sizeof(last_step));
        if (status == PRO_TK_NO_ERROR)
        {
            status = CodexFindNamedSurfaceSelection(solid, L"RIGHT", &datum_proj_refs[1]);
            CodexDebugStepStatusLine("slot_find_datum_proj_ref1", status, last_step, sizeof(last_step));
        }
        if (status == PRO_TK_NO_ERROR)
        {
            proj_edge_refs[0] = datum_proj_refs[0];
            proj_edge_refs[1] = datum_proj_refs[1];
            datum_proj_refs[0] = NULL;
            datum_proj_refs[1] = NULL;
        }
    }
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    if (proj_place_plane_sel != NULL)
    {
        status = ProSelectionCopy(proj_place_plane_sel, &place_plane_sel);
        CodexDebugStepStatusLine("slot_use_projection_surface_as_place_plane", status, last_step, sizeof(last_step));
        if (status != PRO_TK_NO_ERROR) goto cleanup;
    }
    else
    {
        status = CodexFindDefaultDatumPlaneSelections(solid, &place_plane_sel, &orient_plane_sel);
        CodexDebugStepStatusLine("slot_find_default_planes", status, last_step, sizeof(last_step));
        if (status != PRO_TK_NO_ERROR) goto cleanup;
    }

    if (orient_plane_sel == NULL)
    {
        status = CodexFindNamedSurfaceSelection(solid, L"TOP", &orient_plane_sel);
        CodexDebugStepStatusLine("slot_find_orient_plane", status, last_step, sizeof(last_step));
        if (status != PRO_TK_NO_ERROR) goto cleanup;
    }

    orient_dir = CodexPlaceholderOrientDirChoose(place_plane_sel, orient_plane_sel);

    if (proj_place_plane_sel != NULL)
    {
        status = CodexSelectionToSurface(proj_place_plane_sel, solid, &proj_place_plane_surface);
        CodexDebugStepStatusLine("slot_get_projection_surface", status, last_step, sizeof(last_step));
        if (status != PRO_TK_NO_ERROR) goto cleanup;
    }

    status = CodexSelectionToSurface(place_plane_sel, solid, &place_plane_surface);
    CodexDebugStepStatusLine("slot_get_sec_plane_surface", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexSelectionToSurface(orient_plane_sel, solid, &orient_plane_surface);
    CodexDebugStepStatusLine("slot_get_orient_plane_surface", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexCopySurfaceSelectionOfficial(solid, place_plane_surface, &place_plane_tree_sel);
    CodexDebugStepStatusLine("slot_copy_sec_plane_sel_official", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexCopySurfaceSelectionOfficial(solid, orient_plane_surface, &orient_plane_tree_sel);
    CodexDebugStepStatusLine("slot_copy_orient_plane_sel_official", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    CodexDebugStepStatusLine("slot_alloc_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CURVE, &feature_type);
    CodexDebugStepStatusLine("slot_set_feature_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;
    status = ProElemtreeElementAdd(root, NULL, feature_type);
    CodexDebugStepStatusLine("slot_link_feature_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_CURVE_TYPE, PRO_CURVE_TYPE_SKETCHED, &curve_type);
    CodexDebugStepStatusLine("slot_set_curve_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;
    status = ProElemtreeElementAdd(root, NULL, curve_type);
    CodexDebugStepStatusLine("slot_link_curve_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_SECTION, &std_section);
    CodexDebugStepStatusLine("slot_add_std_section_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;
    status = ProElemtreeElementAdd(root, NULL, std_section);
    CodexDebugStepStatusLine("slot_link_std_section_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &setup_plane);
    CodexDebugStepStatusLine("slot_add_setup_plane_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;
    status = ProElemtreeElementAdd(std_section, NULL, setup_plane);
    CodexDebugStepStatusLine("slot_link_setup_plane_shell", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(place_plane_tree_sel, &sketch_plane_ref);
    CodexDebugStepStatusLine("slot_sec_plane_to_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;
    status = ProElementAlloc(PRO_E_STD_SEC_PLANE, &sec_plane);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(sec_plane, sketch_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(setup_plane, NULL, sec_plane);
    CodexDebugStepStatusLine("slot_set_sec_plane_direct", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, view_dir, &view_dir_elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(setup_plane, NULL, view_dir_elem);
    CodexDebugStepStatusLine("slot_set_view_dir_direct", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, orient_dir, &orient_dir_elem);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(setup_plane, NULL, orient_dir_elem);
    CodexDebugStepStatusLine("slot_set_orient_dir_direct", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(orient_plane_tree_sel, &orient_plane_ref);
    CodexDebugStepStatusLine("slot_orient_ref_to_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;
    status = ProElementAlloc(PRO_E_STD_SEC_PLANE_ORIENT_REF, &orient_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(orient_ref, orient_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(setup_plane, NULL, orient_ref);
    CodexDebugStepStatusLine("slot_set_orient_ref_direct", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlCurrentGet(&current_model);
    if (status == PRO_TK_NO_ERROR) status = ProMdlToModelitem(current_model, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    CodexDebugStepStatusLine("slot_prepare_model_sel", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    CodexDebugStepStatusLine("slot_prepare_opts", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    CodexDebugStepStatusLine("slot_create_sketch_feature", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureElemtreeExtract(&feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree);
    CodexDebugStepStatusLine("slot_extract_tree", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR)
    {
        path_items_nested[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[0].path_item.elem_id = PRO_E_STD_SECTION;
        path_items_nested[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[1].path_item.elem_id = PRO_E_SKETCHER;
        status = ProElempathDataSet(sketch_path, path_items_nested, 2);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&cur_sec);
    CodexDebugStepStatusLine("slot_get_cur_sec", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSectionEntityFromProjection(cur_sec, proj_edge_refs[0], &projected_ref_ids[0]);
    CodexDebugStepStatusLine("slot_project_ref0", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;
    status = ProSectionEntityFromProjection(cur_sec, proj_edge_refs[1], &projected_ref_ids[1]);
    CodexDebugStepStatusLine("slot_project_ref1", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexPopulateRectangleSectionEntities(cur_sec, rect_length, rect_width);
    CodexDebugStepStatusLine("slot_build_rect", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFinalizeSectionWithTrace("slot", cur_sec, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
    CodexDebugStepStatusLine("slot_prepare_redefine_path", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;
    status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
    CodexDebugStepStatusLine("slot_prepare_redefine_opts", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;
    redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
    status = ProFeatureWithoptionsRedefine(&comp_path, &feature, created_elemtree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    CodexDebugStepStatusLine("slot_redefine_sketch_feature", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    CodexAppendDebugFile("slot_sketch_geometry_persisted=1");
    status = CodexCreateExternalSketchCut(
        solid,
        &feature,
        depth_value,
        PRO_EXT_CR_IN_SIDE_TWO,
        PRO_EXT_MATERIAL_SIDE_TWO,
        &cut_errors,
        cut_debug,
        sizeof(cut_debug));
    if (status == PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("slot_cut_created=1");
    }
    else if (cut_debug[0] != '\0')
    {
        CodexAppendDebugFile(cut_debug);
    }

cleanup:
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", last_step[0] != '\0' ? last_step : "; no debug generated");
    }
    if (redefine_opts != NULL) ProArrayFree((ProArray *)&redefine_opts);
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (place_plane_tree_sel != NULL) ProSelectionFree(&place_plane_tree_sel);
    if (orient_plane_tree_sel != NULL) ProSelectionFree(&orient_plane_tree_sel);
    if (proj_place_plane_sel != NULL) ProSelectionFree(&proj_place_plane_sel);
    if (datum_proj_refs[0] != NULL) ProSelectionFree(&datum_proj_refs[0]);
    if (datum_proj_refs[1] != NULL) ProSelectionFree(&datum_proj_refs[1]);
    if (proj_edge_refs[0] != NULL) ProSelectionFree(&proj_edge_refs[0]);
    if (proj_edge_refs[1] != NULL) ProSelectionFree(&proj_edge_refs[1]);
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    if (sketch_path != NULL) ProElempathFree(&sketch_path);
    if (created_elemtree != NULL) ProFeatureElemtreeFree(&feature, created_elemtree);
    if (root != NULL) ProElementFree(&root);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    return status;
}

static ProError CodexPopulateCircleSection(ProSection section, double diameter, double unused_value)
{
    ProError status;
    ProWSecerror sec_errors = NULL;
    Pro2dCircledef circle;
    int entity_id;
    ProSectionShape shape = PRO_SECSHAPE_EMPTY;
    char debug_line[128];

    (void)unused_value;
    memset(&circle, 0, sizeof(circle));
    circle.type = PRO_2D_CIRCLE;
    circle.center[0] = 0.0;
    circle.center[1] = 0.0;
    circle.radius = diameter / 2.0;

    status = ProSectionEntityAdd(section, (Pro2dEntdef *)&circle, &entity_id);
    snprintf(debug_line, sizeof(debug_line), "circle_entity_add=%d; radius=%.3f", (int)status, circle.radius);
    CodexAppendDebugFile(debug_line);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSectionEpsilonSet(section, 0.1);
    snprintf(debug_line, sizeof(debug_line), "circle_epsilon_set=%d", (int)status);
    CodexAppendDebugFile(debug_line);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSecerrorAlloc(&sec_errors);
    snprintf(debug_line, sizeof(debug_line), "circle_secerror_alloc=%d", (int)status);
    CodexAppendDebugFile(debug_line);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSectionAutodim(section, &sec_errors);
    snprintf(debug_line, sizeof(debug_line), "circle_autodim=%d", (int)status);
    CodexAppendDebugFile(debug_line);
    if (status != PRO_TK_NO_ERROR)
    {
        ProSecerrorFree(&sec_errors);
        return status;
    }

    status = ProSectionRegenerate(section, &sec_errors);
    snprintf(debug_line, sizeof(debug_line), "circle_regenerate=%d", (int)status);
    CodexAppendDebugFile(debug_line);
    ProSecerrorFree(&sec_errors);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSectionShapeGet(section, &shape);
    snprintf(debug_line, sizeof(debug_line), "circle_shape_get=%d; shape=%d", (int)status, (int)shape);
    CodexAppendDebugFile(debug_line);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    return PRO_TK_NO_ERROR;
}

static ProError CodexBuildCircleSection(ProSection *section, double diameter, double unused_value)
{
    ProError status = ProSection2DAlloc(section);

    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexPopulateCircleSection(*section, diameter, unused_value);
    if (status != PRO_TK_NO_ERROR)
    {
        ProSectionFree(section);
    }

    return status;
}

static ProError CodexPopulateBracketSection(ProSection section, double length, double width)
{
    ProError status;
    ProWSecerror sec_errors = NULL;
    Pro2dLinedef line;
    Pro2dCircledef circle;
    int entity_id;
    double half_length;
    double half_width;
    double slot_half_width;
    double slot_bottom_y;
    double hole_offset_x;
    double hole_center_y;
    double top_hole_center_y;
    double hole_radius;
    double base_size;
    double center_slot_half_width;
    double center_slot_half_height;
    double center_slot_y;
    ProSectionShape shape = PRO_SECSHAPE_EMPTY;
    Pro2dPnt points[8];
    Pro2dPnt center_slot[4];
    int point_index;

    if (length <= 0.0 || width <= 0.0)
    {
        return PRO_TK_BAD_INPUTS;
    }

    half_length = length / 2.0;
    half_width = width / 2.0;
    slot_half_width = length / 6.0;
    slot_bottom_y = half_width - (width / 3.0);
    hole_offset_x = length / 4.0;
    hole_center_y = -width / 6.0;
    top_hole_center_y = half_width - (width / 6.0);
    base_size = length < width ? length : width;
    hole_radius = base_size / 12.0;
    center_slot_half_width = length / 8.0;
    center_slot_half_height = width / 10.0;
    center_slot_y = -width / 24.0;
    if (hole_radius <= 0.0)
    {
        return PRO_TK_BAD_INPUTS;
    }

    points[0][0] = -half_length;
    points[0][1] = -half_width;
    points[1][0] = half_length;
    points[1][1] = -half_width;
    points[2][0] = half_length;
    points[2][1] = half_width;
    points[3][0] = slot_half_width;
    points[3][1] = half_width;
    points[4][0] = slot_half_width;
    points[4][1] = slot_bottom_y;
    points[5][0] = -slot_half_width;
    points[5][1] = slot_bottom_y;
    points[6][0] = -slot_half_width;
    points[6][1] = half_width;
    points[7][0] = -half_length;
    points[7][1] = half_width;

    memset(&line, 0, sizeof(line));
    line.type = PRO_2D_LINE;

    for (point_index = 0; point_index < 8; point_index++)
    {
        int next_index = (point_index + 1) % 8;

        line.end1[0] = points[point_index][0];
        line.end1[1] = points[point_index][1];
        line.end2[0] = points[next_index][0];
        line.end2[1] = points[next_index][1];

        status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }
    }

    memset(&circle, 0, sizeof(circle));
    circle.type = PRO_2D_CIRCLE;
    circle.center[0] = -hole_offset_x;
    circle.center[1] = hole_center_y;
    circle.radius = hole_radius;
    status = ProSectionEntityAdd(section, (Pro2dEntdef *)&circle, &entity_id);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    circle.center[0] = -hole_offset_x;
    circle.center[1] = top_hole_center_y;
    status = ProSectionEntityAdd(section, (Pro2dEntdef *)&circle, &entity_id);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    circle.center[0] = hole_offset_x;
    circle.center[1] = top_hole_center_y;
    status = ProSectionEntityAdd(section, (Pro2dEntdef *)&circle, &entity_id);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    center_slot[0][0] = -center_slot_half_width;
    center_slot[0][1] = center_slot_y - center_slot_half_height;
    center_slot[1][0] = center_slot_half_width;
    center_slot[1][1] = center_slot_y - center_slot_half_height;
    center_slot[2][0] = center_slot_half_width;
    center_slot[2][1] = center_slot_y + center_slot_half_height;
    center_slot[3][0] = -center_slot_half_width;
    center_slot[3][1] = center_slot_y + center_slot_half_height;

    for (point_index = 0; point_index < 4; point_index++)
    {
        int next_index = (point_index + 1) % 4;

        line.end1[0] = center_slot[point_index][0];
        line.end1[1] = center_slot[point_index][1];
        line.end2[0] = center_slot[next_index][0];
        line.end2[1] = center_slot[next_index][1];

        status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }
    }

    circle.center[0] = hole_offset_x;
    circle.center[1] = hole_center_y;
    status = ProSectionEntityAdd(section, (Pro2dEntdef *)&circle, &entity_id);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSectionEpsilonSet(section, 0.1);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSecerrorAlloc(&sec_errors);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSectionAutodim(section, &sec_errors);
    if (status != PRO_TK_NO_ERROR)
    {
        ProSecerrorFree(&sec_errors);
        return status;
    }

    status = ProSectionRegenerate(section, &sec_errors);
    ProSecerrorFree(&sec_errors);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSectionShapeGet(section, &shape);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    if (shape == PRO_SECSHAPE_EMPTY)
    {
        return PRO_TK_GENERAL_ERROR;
    }

    return PRO_TK_NO_ERROR;
}

static ProError CodexBuildBracketSection(ProSection *section, double length, double width)
{
    ProError status = ProSection2DAlloc(section);

    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexPopulateBracketSection(*section, length, width);
    if (status != PRO_TK_NO_ERROR)
    {
        ProSectionFree(section);
    }

    return status;
}

static ProError CodexPopulateRibSectionEntities(ProSection section, double length, double width)
{
    ProError status;
    Pro2dLinedef line;
    int entity_id;
    double rib_height;
    double rib_width;
    double rib_gap;
    double slot_half_width;
    double slot_bottom_y;
    double half_width;
    double left_center_x;
    double right_center_x;
    ProSectionShape shape = PRO_SECSHAPE_EMPTY;
    Pro2dPnt left_rect[4];
    Pro2dPnt right_rect[4];
    int point_index;

    if (length <= 0.0 || width <= 0.0)
    {
        return PRO_TK_BAD_INPUTS;
    }

    slot_half_width = length / 6.0;
    half_width = width / 2.0;
    slot_bottom_y = half_width - (width / 3.0);
    rib_height = (half_width - slot_bottom_y) * 0.9;
    rib_width = length / 24.0;
    rib_gap = length / 8.0;
    left_center_x = -rib_gap / 2.0;
    right_center_x = rib_gap / 2.0;

    if (rib_width <= 0.0 || rib_height <= 0.0 || rib_gap <= 0.0 || rib_gap >= (slot_half_width * 1.5))
    {
        return PRO_TK_BAD_INPUTS;
    }

    left_rect[0][0] = left_center_x - rib_width / 2.0;
    left_rect[0][1] = slot_bottom_y;
    left_rect[1][0] = left_center_x + rib_width / 2.0;
    left_rect[1][1] = slot_bottom_y;
    left_rect[2][0] = left_center_x + rib_width / 2.0;
    left_rect[2][1] = slot_bottom_y + rib_height;
    left_rect[3][0] = left_center_x - rib_width / 2.0;
    left_rect[3][1] = slot_bottom_y + rib_height;

    right_rect[0][0] = right_center_x - rib_width / 2.0;
    right_rect[0][1] = slot_bottom_y;
    right_rect[1][0] = right_center_x + rib_width / 2.0;
    right_rect[1][1] = slot_bottom_y;
    right_rect[2][0] = right_center_x + rib_width / 2.0;
    right_rect[2][1] = slot_bottom_y + rib_height;
    right_rect[3][0] = right_center_x - rib_width / 2.0;
    right_rect[3][1] = slot_bottom_y + rib_height;

    memset(&line, 0, sizeof(line));
    line.type = PRO_2D_LINE;

    for (point_index = 0; point_index < 4; point_index++)
    {
        int next_index = (point_index + 1) % 4;
        line.end1[0] = left_rect[point_index][0];
        line.end1[1] = left_rect[point_index][1];
        line.end2[0] = left_rect[next_index][0];
        line.end2[1] = left_rect[next_index][1];
        status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }
    }

    for (point_index = 0; point_index < 4; point_index++)
    {
        int next_index = (point_index + 1) % 4;
        line.end1[0] = right_rect[point_index][0];
        line.end1[1] = right_rect[point_index][1];
        line.end2[0] = right_rect[next_index][0];
        line.end2[1] = right_rect[next_index][1];
        status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }
    }

    return PRO_TK_NO_ERROR;
}

static ProError CodexFinalizeRibSection(ProSection section)
{
    ProError status;
    ProWSecerror sec_errors = NULL;
    ProSectionShape shape = PRO_SECSHAPE_EMPTY;

    status = ProSectionEpsilonSet(section, 0.1);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSecerrorAlloc(&sec_errors);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSectionAutodim(section, &sec_errors);
    if (status != PRO_TK_NO_ERROR)
    {
        ProSecerrorFree(&sec_errors);
        return status;
    }

    status = ProSectionRegenerate(section, &sec_errors);
    ProSecerrorFree(&sec_errors);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSectionShapeGet(section, &shape);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    if (shape == PRO_SECSHAPE_EMPTY)
    {
        return PRO_TK_GENERAL_ERROR;
    }

    return PRO_TK_NO_ERROR;
}

static ProError CodexPopulateRibSection(ProSection section, double length, double width)
{
    ProError status = CodexPopulateRibSectionEntities(section, length, width);

    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    return CodexFinalizeRibSection(section);
}

static ProError CodexBuildRibSection(ProSection *section, double length, double width)
{
    ProError status = ProSection2DAlloc(section);

    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexPopulateRibSection(*section, length, width);
    if (status != PRO_TK_NO_ERROR)
    {
        ProSectionFree(section);
    }

    return status;
}

typedef ProError (*CodexSectionBuilderFn)(ProSection *section, double primary_size, double secondary_size);

static ProError CodexPopulateSectionForBuilder(
    ProSection section,
    CodexSectionBuilderFn section_builder,
    double primary_size,
    double secondary_size)
{
    if (section == NULL || section_builder == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    if (section_builder == CodexBuildRectangleSection)
    {
        return CodexPopulateRectangleSection(section, primary_size, secondary_size);
    }
    if (section_builder == CodexBuildCircleSection)
    {
        return CodexPopulateCircleSection(section, primary_size, secondary_size);
    }
    if (section_builder == CodexBuildHexagonSection)
    {
        return CodexPopulateHexagonSection(section, primary_size, secondary_size);
    }
    if (section_builder == CodexBuildLSection)
    {
        return CodexPopulateLSection(section, primary_size, secondary_size);
    }
    if (section_builder == CodexBuildProfileJsonSection)
    {
        return CodexPopulateProfileJsonSection(section, primary_size, secondary_size);
    }
    if (section_builder == CodexBuildRibSection)
    {
        return CodexPopulateRibSection(section, primary_size, secondary_size);
    }

    return PRO_TK_NOT_IMPLEMENTED;
}

static ProError CodexBuildSketchedCurveTree(
    ProSelection sketch_plane_sel,
    ProSelection orient_plane_sel,
    int orient_dir_value,
    ProSection section,
    ProElement *root)
{
    ProError status;
    ProElement feature_type = NULL;
    ProElement curve_type = NULL;
    ProElement std_section = NULL;
    ProElement setup_plane = NULL;
    ProElement sketcher = NULL;
    ProElement std_section_children[2];
    ProElement root_children[3];
    int view_dir_value = PRO_SEC_VIEW_DIR_SIDE_ONE;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, root);
    CodexAppendDebugStatus("build_tree.alloc_root", status);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    CodexAppendDebugFile("build_curve_tree=use_named_surface_selections");

    status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CURVE, &feature_type);
    CodexAppendDebugStatus("build_tree.feature_type", status);
    if (status != PRO_TK_NO_ERROR) return status;
    status = CodexElementInt(PRO_E_CURVE_TYPE, PRO_CURVE_TYPE_SKETCHED, &curve_type);
    CodexAppendDebugStatus("build_tree.curve_type", status);
    if (status != PRO_TK_NO_ERROR) return status;
    status = ProElementAlloc(PRO_E_STD_SECTION, &std_section);
    CodexAppendDebugStatus("build_tree.alloc_std_section", status);
    if (status != PRO_TK_NO_ERROR) return status;
    status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &setup_plane);
    CodexAppendDebugStatus("build_tree.alloc_setup_plane", status);
    if (status != PRO_TK_NO_ERROR) return status;
    status = CodexElemtreeValueElementAdd(setup_plane, PRO_E_STD_SEC_PLANE, PRO_VALUE_TYPE_SELECTION, (ProAppData)sketch_plane_sel);
    CodexAppendDebugStatus("build_tree.set_sec_plane_direct", status);
    if (status != PRO_TK_NO_ERROR) return status;
    status = CodexElemtreeValueElementAdd(setup_plane, PRO_E_STD_SEC_PLANE_VIEW_DIR, PRO_VALUE_TYPE_INT, (ProAppData)&view_dir_value);
    CodexAppendDebugStatus("build_tree.set_view_dir_direct", status);
    if (status != PRO_TK_NO_ERROR) return status;
    status = CodexElemtreeValueElementAdd(setup_plane, PRO_E_STD_SEC_PLANE_ORIENT_DIR, PRO_VALUE_TYPE_INT, (ProAppData)&orient_dir_value);
    CodexAppendDebugStatus("build_tree.set_orient_dir_direct", status);
    if (status != PRO_TK_NO_ERROR) return status;
    status = CodexElemtreeValueElementAdd(setup_plane, PRO_E_STD_SEC_PLANE_ORIENT_REF, PRO_VALUE_TYPE_SELECTION, (ProAppData)orient_plane_sel);
    CodexAppendDebugStatus("build_tree.set_orient_ref_direct", status);
    if (status != PRO_TK_NO_ERROR) return status;
    status = CodexElementPointer(PRO_E_SKETCHER, (ProAppData)section, &sketcher);
    CodexAppendDebugStatus("build_tree.set_sketcher", status);
    if (status != PRO_TK_NO_ERROR) return status;

    std_section_children[0] = setup_plane;
    std_section_children[1] = sketcher;
    status = CodexSetChildren(std_section, std_section_children, 2);
    CodexAppendDebugStatus("build_tree.link_std_section_shell", status);
    if (status != PRO_TK_NO_ERROR) return status;

    root_children[0] = feature_type;
    root_children[1] = curve_type;
    root_children[2] = std_section;
    status = CodexSetChildren(*root, root_children, 3);
    CodexAppendDebugStatus("build_tree.link_root", status);
    return status;
}

static ProError CodexBuildMinimalSketchedCurveTree(ProElement *root)
{
    ProError status;
    ProElement feature_type = NULL;
    ProElement curve_type = NULL;
    ProElement root_children[2];

    status = ProElementAlloc(PRO_E_FEATURE_TREE, root);
    CodexAppendDebugStatus("minimal_tree.alloc_root", status);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CURVE, &feature_type);
    CodexAppendDebugStatus("minimal_tree.feature_type", status);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexElementInt(PRO_E_CURVE_TYPE, PRO_CURVE_TYPE_SKETCHED, &curve_type);
    CodexAppendDebugStatus("minimal_tree.curve_type", status);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    root_children[0] = feature_type;
    root_children[1] = curve_type;
    status = CodexSetChildren(*root, root_children, 2);
    CodexAppendDebugStatus("minimal_tree.link_root", status);
    return status;
}

static ProError CodexBuildStagedSketchCurveTree(
    ProSelection sketch_plane_sel,
    ProSelection orient_plane_sel,
    int orient_dir_value,
    ProElement *root)
{
    ProError status;
    ProElement feature_type = NULL;
    ProElement curve_type = NULL;
    ProElement std_section = NULL;
    ProElement setup_plane = NULL;
    ProElement sec_plane = NULL;
    ProElement view_dir = NULL;
    ProElement orient_dir = NULL;
    ProElement orient_ref = NULL;
    int view_dir_value = PRO_SEC_VIEW_DIR_SIDE_ONE;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, root);
    CodexDebugStepStatusLine("second_staged_alloc_root", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CURVE, &feature_type);
    CodexDebugStepStatusLine("second_staged_set_feature_type", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexElementInt(PRO_E_CURVE_TYPE, PRO_CURVE_TYPE_SKETCHED, &curve_type);
    CodexDebugStepStatusLine("second_staged_set_curve_type", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProElementAlloc(PRO_E_STD_SECTION, &std_section);
    CodexDebugStepStatusLine("second_staged_add_std_section_alloc", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProElemtreeElementAdd(*root, NULL, std_section);
    CodexDebugStepStatusLine("second_staged_link_std_section_root", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &setup_plane);
    CodexDebugStepStatusLine("second_staged_add_setup_plane_alloc", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProElemtreeElementAdd(std_section, NULL, setup_plane);
    CodexDebugStepStatusLine("second_staged_link_setup_plane_shell", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexElementSelection(PRO_E_STD_SEC_PLANE, sketch_plane_sel, &sec_plane);
    CodexDebugStepStatusLine("second_staged_set_sec_plane_alloc", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    status = ProElemtreeElementAdd(setup_plane, NULL, sec_plane);
    CodexDebugStepStatusLine("second_staged_set_sec_plane_direct", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, view_dir_value, &view_dir);
    CodexDebugStepStatusLine("second_staged_set_view_dir_alloc", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    status = ProElemtreeElementAdd(setup_plane, NULL, view_dir);
    CodexDebugStepStatusLine("second_staged_set_view_dir_direct", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, orient_dir_value, &orient_dir);
    CodexDebugStepStatusLine("second_staged_set_orient_dir_alloc", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    status = ProElemtreeElementAdd(setup_plane, NULL, orient_dir);
    CodexDebugStepStatusLine("second_staged_set_orient_dir_direct", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexElementSelection(PRO_E_STD_SEC_PLANE_ORIENT_REF, orient_plane_sel, &orient_ref);
    CodexDebugStepStatusLine("second_staged_set_orient_ref_alloc", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    status = ProElemtreeElementAdd(setup_plane, NULL, orient_ref);
    CodexDebugStepStatusLine("second_staged_set_orient_ref_direct", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    CodexDebugStepStatusLine("second_staged_link_setup_plane", PRO_TK_NO_ERROR, NULL, 0);

    CodexAppendDebugFile("second_staged_skip_precreate_sketcher=1");

    status = ProElemtreeElementAdd(*root, NULL, feature_type);
    CodexDebugStepStatusLine("second_staged_link_feature_type", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProElemtreeElementAdd(*root, NULL, curve_type);
    CodexDebugStepStatusLine("second_staged_link_curve_type", status, NULL, 0);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    CodexDebugStepStatusLine("second_staged_link_std_section_shell", PRO_TK_NO_ERROR, NULL, 0);

    CodexAppendDebugFile("second_staged_curve_tree_ready=0(NO_ERROR)");
    return PRO_TK_NO_ERROR;
}

static ProError CodexExtractSketchSection(
    ProFeature *feature,
    ProElement *created_elemtree,
    ProElement *sketch_element,
    ProSection *section)
{
    ProError status;
    ProElempath path = NULL;
    ProElempathItem path_items[] = {
        {PRO_ELEM_PATH_ITEM_TYPE_ID, PRO_E_STD_SECTION},
        {PRO_ELEM_PATH_ITEM_TYPE_ID, PRO_E_SKETCHER}};

    if (created_elemtree == NULL || *created_elemtree == NULL)
    {
        status = ProFeatureElemtreeExtract(feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, created_elemtree);
        CodexAppendDebugStatus("extract_tree", status);
        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }
    }

    status = ProElempathAlloc(&path);
    CodexAppendDebugStatus("extract_path_alloc", status);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProElempathDataSet(path, path_items, 2);
    CodexAppendDebugStatus("extract_path_set", status);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProElemtreeElementGet(*created_elemtree, path, sketch_element);
        CodexAppendDebugStatus("extract_sketch_elem", status);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProElementSpecialvalueGet(*sketch_element, NULL, (ProAppData *)section);
        CodexAppendDebugStatus("extract_sketch_handle", status);
    }

    ProElempathFree(&path);
    return status;
}

static ProError CodexSolidToSelection(ProSolid solid, ProSelection *selection)
{
    ProError status;
    ProModelitem model_item;

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    return ProSelectionAlloc(NULL, &model_item, selection);
}

static ProError CodexOwnerSelectionFromReference(
    ProSolid solid,
    ProSelection reference_sel,
    ProSelection *model_sel_out)
{
    ProError status;
    ProAsmcomppath comp_path;
    ProModelitem ref_model_item;
    ProModelitem owner_model_item;

    if (solid == NULL || reference_sel == NULL || model_sel_out == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *model_sel_out = NULL;
    memset(&comp_path, 0, sizeof(comp_path));
    memset(&ref_model_item, 0, sizeof(ref_model_item));
    memset(&owner_model_item, 0, sizeof(owner_model_item));

    status = ProSelectionAsmcomppathGet(reference_sel, &comp_path);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSelectionModelitemGet(reference_sel, &ref_model_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProMdlToModelitem(ref_model_item.owner, &owner_model_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    if (ref_model_item.owner == (ProMdl)solid)
    {
        return ProSelectionAlloc(NULL, &owner_model_item, model_sel_out);
    }

    return ProSelectionAlloc(&comp_path, &owner_model_item, model_sel_out);
}

static ProError CodexFindNamedSurfaceSelection(
    ProSolid solid,
    const wchar_t *name,
    ProSelection *selection)
{
    ProError status;
    ProModelitem model_item;

    status = ProModelitemByNameInit((ProMdl)solid, PRO_SURFACE, (wchar_t *)name, &model_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSelectionAlloc(NULL, &model_item, selection);
    return status;
}

static ProError CodexFindNamedCsysSelection(
    ProSolid solid,
    const wchar_t *name,
    ProSelection *selection)
{
    ProError status;
    ProModelitem model_item;

    status = ProModelitemByNameInit((ProMdl)solid, PRO_CSYS, (wchar_t *)name, &model_item);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    return ProSelectionAlloc(NULL, &model_item, selection);
}

static const char *CodexDatumReferenceKindLabel(CodexDatumReferenceKind kind)
{
    switch (kind)
    {
    case CODEX_DATUM_REF_PLANAR_SURFACE:
        return "planar_surface";
    case CODEX_DATUM_REF_CSYS:
        return "csys";
    default:
        return "unknown";
    }
}

static ProError CodexInspectReferenceSelectionKind(
    ProSolid solid,
    ProSelection selection,
    CodexDatumReferenceKind *kind_out,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProModelitem model_item;
    ProSurface surface = NULL;
    ProSrftype surface_type;
    char local_log[256] = "";

    if (selection == NULL || kind_out == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *kind_out = CODEX_DATUM_REF_UNKNOWN;
    memset(&model_item, 0, sizeof(model_item));

    status = ProSelectionModelitemGet(selection, &model_item);
    CodexAppendStageStatus(local_log, sizeof(local_log), "inspect_ref_modelitem", status);
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    if (model_item.type == PRO_SURFACE)
    {
        status = CodexSelectionToSurface(selection, solid, &surface);
        CodexAppendStageStatus(local_log, sizeof(local_log), "inspect_ref_surface_cast", status);
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProSurfaceTypeGet(surface, &surface_type);
            CodexAppendStageStatus(local_log, sizeof(local_log), "inspect_ref_surface_type", status);
        }
        if (status == PRO_TK_NO_ERROR && surface_type == PRO_SRF_PLANE)
        {
            *kind_out = CODEX_DATUM_REF_PLANAR_SURFACE;
        }
        else if (status == PRO_TK_NO_ERROR)
        {
            status = PRO_TK_BAD_INPUTS;
            CodexAppendText(local_log, sizeof(local_log), "; inspect_ref_non_planar_surface");
        }
    }
    else if (model_item.type == PRO_CSYS)
    {
        *kind_out = CODEX_DATUM_REF_CSYS;
        status = PRO_TK_NO_ERROR;
    }
    else
    {
        status = PRO_TK_BAD_INPUTS;
        {
            char fragment[96];
            snprintf(fragment, sizeof(fragment), "; inspect_ref_unsupported_type=%d", model_item.type);
            CodexAppendText(local_log, sizeof(local_log), fragment);
        }
    }

cleanup:
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s; inspect_ref_kind=%s", local_log, CodexDatumReferenceKindLabel(*kind_out));
    }
    return status;
}

static ProError CodexResolveNamedDatumReference(
    ProSolid solid,
    const wchar_t *name,
    ProSelection *selection_out,
    CodexDatumReferenceKind *kind_out,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    char local_log[512] = "";
    char inspect_log[256] = "";

    if (selection_out == NULL || kind_out == NULL || name == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *selection_out = NULL;
    *kind_out = CODEX_DATUM_REF_UNKNOWN;

    status = CodexFindNamedDatumPlaneReferenceSelection(
        solid,
        name,
        selection_out,
        local_log,
        sizeof(local_log));
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindNamedCsysSelection(solid, name, selection_out);
        CodexAppendStageStatus(local_log, sizeof(local_log), "resolve_named_csys_fallback", status);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexInspectReferenceSelectionKind(
            solid,
            *selection_out,
            kind_out,
            inspect_log,
            sizeof(inspect_log));
        if (inspect_log[0] != '\0')
        {
            CodexAppendText(local_log, sizeof(local_log), "; ");
            CodexAppendText(local_log, sizeof(local_log), inspect_log);
        }
    }
    if (status != PRO_TK_NO_ERROR && *selection_out != NULL)
    {
        ProSelectionFree(selection_out);
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", local_log);
    }
    return status;
}

static ProError CodexCreateDatumPlaneFromNamedReference(
    ProSolid solid,
    const wchar_t *reference_name,
    double offset_value,
    const wchar_t *feature_name,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProSelection reference_sel = NULL;
    CodexDatumReferenceKind reference_kind = CODEX_DATUM_REF_UNKNOWN;
    char resolve_log[512] = "";
    char create_log[512] = "";
    char local_log[1200] = "";

    if (reference_name == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    CodexAppendDebugFile("datum_from_ref=resolve_reference_begin");
    status = CodexResolveNamedDatumReference(
        solid,
        reference_name,
        &reference_sel,
        &reference_kind,
        resolve_log,
        sizeof(resolve_log));
    CodexAppendStageStatus(local_log, sizeof(local_log), "datum_from_ref_resolve", status);
    if (resolve_log[0] != '\0')
    {
        CodexAppendText(local_log, sizeof(local_log), "; ");
        CodexAppendText(local_log, sizeof(local_log), resolve_log);
    }

    if (status == PRO_TK_NO_ERROR && reference_kind != CODEX_DATUM_REF_PLANAR_SURFACE)
    {
        status = PRO_TK_BAD_INPUTS;
        CodexAppendText(local_log, sizeof(local_log), "; datum_from_ref_requires_planar_surface_reference");
    }

    if (status == PRO_TK_NO_ERROR)
    {
        char offset_line[128];
        snprintf(offset_line, sizeof(offset_line), "datum_from_ref_offset=%.3f", offset_value);
        CodexAppendDebugFile(offset_line);
        status = CodexCreateOffsetDatumPlaneSelection(
            solid,
            reference_sel,
            offset_value,
            feature_name,
            NULL,
            create_log,
            sizeof(create_log));
        CodexAppendStageStatus(local_log, sizeof(local_log), "datum_from_ref_create", status);
        if (create_log[0] != '\0')
        {
            CodexAppendText(local_log, sizeof(local_log), "; ");
            CodexAppendText(local_log, sizeof(local_log), create_log);
        }
    }

    if (reference_sel != NULL)
    {
        ProSelectionFree(&reference_sel);
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", local_log);
    }
    return status;
}

static ProError CodexCreateChainedOffsetDatumPlanes(
    ProSolid solid,
    const wchar_t *reference_name,
    double offset1,
    double offset2,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    char local_log[1400] = "";
    char first_log[512] = "";
    char second_log[512] = "";
    wchar_t first_plane_name[64];

    if (solid == NULL || reference_name == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    swprintf(first_plane_name, sizeof(first_plane_name) / sizeof(first_plane_name[0]), L"CDEX_CHAIN_PLANE_1");

    status = CodexCreateDatumPlaneFromNamedReference(
        solid,
        reference_name,
        offset1,
        first_plane_name,
        first_log,
        sizeof(first_log));
    CodexAppendStageStatus(local_log, sizeof(local_log), "chain_plane_first", status);
    if (first_log[0] != '\0')
    {
        CodexAppendText(local_log, sizeof(local_log), "; ");
        CodexAppendText(local_log, sizeof(local_log), first_log);
    }
    if (status != PRO_TK_NO_ERROR)
    {
        if (debug_log != NULL && debug_log_size > 0)
        {
            snprintf(debug_log, debug_log_size, "%s", local_log);
        }
        return status;
    }

    status = CodexCreateDatumPlaneFromNamedReference(
        solid,
        first_plane_name,
        offset2,
        L"CDEX_CHAIN_PLANE_2",
        second_log,
        sizeof(second_log));
    CodexAppendStageStatus(local_log, sizeof(local_log), "chain_plane_second", status);
    if (second_log[0] != '\0')
    {
        CodexAppendText(local_log, sizeof(local_log), "; ");
        CodexAppendText(local_log, sizeof(local_log), second_log);
    }

    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", local_log);
    }
    return status;
}

static void CodexProbeNamedModelitemSelection(
    ProSolid solid,
    ProType type,
    const wchar_t *name,
    char *debug_log,
    size_t debug_log_size,
    const char *label)
{
    ProError status;
    ProModelitem model_item;
    ProSelection selection = NULL;
    char fragment[160];

    status = ProModelitemByNameInit((ProMdl)solid, type, (wchar_t *)name, &model_item);
    snprintf(
        fragment,
        sizeof(fragment),
        "; probe_%s_by_name=%d(%s)",
        label,
        status,
        CodexErrorLabel(status));
    CodexAppendText(debug_log, debug_log_size, fragment);

    if (status == PRO_TK_NO_ERROR)
    {
        status = ProSelectionAlloc(NULL, &model_item, &selection);
        snprintf(
            fragment,
            sizeof(fragment),
            "; probe_%s_sel=%d(%s)",
            label,
            status,
            CodexErrorLabel(status));
        CodexAppendText(debug_log, debug_log_size, fragment);
    }

    if (selection != NULL)
    {
        ProSelectionFree(&selection);
    }
}

static ProError CodexFindDefaultDatumPlaneSelections(
    ProSolid solid,
    ProSelection *place_plane,
    ProSelection *orient_plane)
{
    ProError status;

    status = CodexFindNamedSurfaceSelection(solid, L"FRONT", place_plane);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexFindNamedSurfaceSelection(solid, L"TOP", orient_plane);
    if (status != PRO_TK_NO_ERROR)
    {
        ProSelectionFree(place_plane);
        return status;
    }

    return status;
}

typedef struct CodexPlaneScanContext
{
    ProSolid solid;
    ProSelection plane_selections[2];
    int plane_count;
} CodexPlaneScanContext;

typedef struct CodexEdgeReferenceContext
{
    ProSolid solid;
    ProSurface surface;
    ProSelection selections[32];
    double directions[32][3];
    double lengths[32];
    double centers[32][3];
    double min_z[32];
    double max_z[32];
    int count;
} CodexEdgeReferenceContext;

static ProError CodexVisitPlaneSurfaceCollectEdges(
    ProSurface surface,
    ProError status,
    ProAppData app_data);

typedef struct CodexProjectionSurfaceContext
{
    ProSolid solid;
    ProSelection surface_selection;
    ProSelection edge_refs[2];
    int found;
} CodexProjectionSurfaceContext;

typedef struct CodexLargestPlaneSurfaceContext
{
    ProSolid solid;
    ProSelection surface_selection;
    ProSelection edge_refs[2];
    double best_score;
    int found;
} CodexLargestPlaneSurfaceContext;

typedef struct CodexPlaneCountContext
{
    int plane_count;
} CodexPlaneCountContext;

typedef struct CodexSolidGeoReport
{
    int default_plane_pair_found;
    int outline_found;
    double outline_min[3];
    double outline_max[3];
    double overall_size[3];
    int planar_surface_count;
    int largest_plane_found;
    double largest_plane_score;
    int largest_plane_edge_pair_found;
    double largest_plane_edge_len_1;
    double largest_plane_edge_len_2;
    int projection_surface_found;
    int projection_global_pair_found;
    int projection_global_edge_pool_count;
    int datum_projection_pair_found;
    char primary_placement_face_role[64];
    double primary_placement_face_score;
    double primary_placement_face_confidence;
    char primary_placement_face_evidence[160];
    char orientation_reference_role[64];
    double orientation_reference_confidence;
    char orientation_reference_evidence[160];
    int target_point_ready;
    double target_point[3];
    char target_point_role[64];
    double target_point_confidence;
    char target_point_evidence[160];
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
    char inferred_modeling_method[160];
    char inferred_feature_chain[1024];
    char feature_parameter_chain[4096];
} CodexSolidGeoReport;

static ProError CodexVisitModelPlaneSurface(
    ProSurface surface,
    ProError status,
    ProAppData app_data)
{
    CodexPlaneScanContext *context = (CodexPlaneScanContext *)app_data;
    ProSrftype surface_type;
    ProModelitem surface_item;
    ProError local_status;
    char line[128];

    if (status != PRO_TK_NO_ERROR || context == NULL)
    {
        return status;
    }

    if (context->plane_count >= 2)
    {
        return PRO_TK_NO_ERROR;
    }

    local_status = ProSurfaceTypeGet(surface, &surface_type);
    if (local_status != PRO_TK_NO_ERROR)
    {
        return local_status;
    }

    if (surface_type != PRO_SRF_PLANE)
    {
        return PRO_TK_NO_ERROR;
    }

    local_status = ProSurfaceToGeomitem(context->solid, surface, &surface_item);
    if (local_status != PRO_TK_NO_ERROR)
    {
        return local_status;
    }

    local_status = ProSelectionAlloc(NULL, &surface_item, &context->plane_selections[context->plane_count]);
    if (local_status != PRO_TK_NO_ERROR)
    {
        return local_status;
    }

    context->plane_count++;
    snprintf(line, sizeof(line), "stage=face_scan_found_plane; count=%d", context->plane_count);
    CodexAppendDebugFile(line);
    return PRO_TK_NO_ERROR;
}

static ProError CodexVisitCountPlaneSurface(
    ProSurface surface,
    ProError status,
    ProAppData app_data)
{
    CodexPlaneCountContext *context = (CodexPlaneCountContext *)app_data;
    ProSrftype surface_type;

    if (status != PRO_TK_NO_ERROR || context == NULL)
    {
        return status;
    }

    status = ProSurfaceTypeGet(surface, &surface_type);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    if (surface_type == PRO_SRF_PLANE)
    {
        context->plane_count++;
    }

    return PRO_TK_NO_ERROR;
}

static ProError CodexFindModelPlaneSurfaceSelections(
    ProSolid solid,
    ProSelection *place_plane,
    ProSelection *orient_plane)
{
    ProError status;
    ProSolidBody *bodies = NULL;
    int body_count = 0;
    int body_index;
    CodexPlaneScanContext context;
    char line[160];

    memset(&context, 0, sizeof(context));
    context.solid = solid;

    CodexAppendDebugFile("stage=face_scan_begin");
    status = ProSolidBodiesCollect(solid, &bodies);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArraySizeGet((ProArray)bodies, &body_count);
    }

    if (status == PRO_TK_NO_ERROR)
    {
        for (body_index = 0; body_index < body_count && context.plane_count < 2; body_index++)
        {
            status = ProSolidBodySurfaceVisit(&bodies[body_index], CodexVisitModelPlaneSurface, &context);
            if (status != PRO_TK_NO_ERROR)
            {
                break;
            }
        }
    }

    if (status == PRO_TK_NO_ERROR && context.plane_count < 2)
    {
        status = PRO_TK_E_NOT_FOUND;
    }

    snprintf(
        line,
        sizeof(line),
        "stage=face_scan_done; count=%d; status=%d(%s)",
        context.plane_count,
        status,
        CodexErrorLabel(status));
    CodexAppendDebugFile(line);

    if (status == PRO_TK_NO_ERROR)
    {
        *place_plane = context.plane_selections[0];
        *orient_plane = context.plane_selections[1];
    }
    else
    {
        if (context.plane_selections[0] != NULL)
        {
            ProSelectionFree(&context.plane_selections[0]);
        }
        if (context.plane_selections[1] != NULL)
        {
            ProSelectionFree(&context.plane_selections[1]);
        }
    }

    if (bodies != NULL)
    {
        ProArrayFree((ProArray *)&bodies);
    }

    return status;
}

static ProError CodexVisitContourLineEdge(
    ProEdge edge,
    ProError status,
    ProAppData app_data)
{
    CodexEdgeReferenceContext *context = (CodexEdgeReferenceContext *)app_data;
    ProGeomitemdata *edge_data = NULL;
    ProCurvedata *curve_data = NULL;
    ProEnttype curve_type = PRO_ENT_NONE;
    Pro3dPnt end1;
    Pro3dPnt end2;
    ProGeomitem edge_item;
    ProSelection edge_sel = NULL;
    double dx;
    double dy;
    double dz;
    double length_sq;

    if (status != PRO_TK_NO_ERROR || context == NULL)
    {
        return status;
    }

    if (context->count >= 32)
    {
        return PRO_TK_NO_ERROR;
    }

    status = ProEdgeDataGet(edge, &edge_data);
    if (status != PRO_TK_NO_ERROR || edge_data == NULL)
    {
        return PRO_TK_NO_ERROR;
    }

    curve_data = PRO_CURVE_DATA(edge_data);
    if (curve_data == NULL)
    {
        ProGeomitemdataFree(&edge_data);
        return PRO_TK_NO_ERROR;
    }

    status = ProCurvedataTypeGet(curve_data, &curve_type);
    if (status != PRO_TK_NO_ERROR || curve_type != PRO_ENT_LINE)
    {
        ProGeomitemdataFree(&edge_data);
        return PRO_TK_NO_ERROR;
    }

    status = ProLinedataGet(curve_data, end1, end2);
    if (status != PRO_TK_NO_ERROR)
    {
        ProGeomitemdataFree(&edge_data);
        return PRO_TK_NO_ERROR;
    }

    dx = end2[0] - end1[0];
    dy = end2[1] - end1[1];
    dz = end2[2] - end1[2];
    length_sq = dx * dx + dy * dy + dz * dz;
    if (length_sq <= 1e-12)
    {
        ProGeomitemdataFree(&edge_data);
        return PRO_TK_NO_ERROR;
    }

    status = ProEdgeToGeomitem(context->solid, edge, &edge_item);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProSelectionAlloc(NULL, &edge_item, &edge_sel);
    }

    if (status == PRO_TK_NO_ERROR && edge_sel != NULL)
    {
        double inv_len = 1.0 / sqrt(length_sq);
        int idx = context->count;
        context->selections[idx] = edge_sel;
        context->directions[idx][0] = dx * inv_len;
        context->directions[idx][1] = dy * inv_len;
        context->directions[idx][2] = dz * inv_len;
        context->lengths[idx] = sqrt(length_sq);
        context->centers[idx][0] = (end1[0] + end2[0]) * 0.5;
        context->centers[idx][1] = (end1[1] + end2[1]) * 0.5;
        context->centers[idx][2] = (end1[2] + end2[2]) * 0.5;
        context->min_z[idx] = end1[2] < end2[2] ? end1[2] : end2[2];
        context->max_z[idx] = end1[2] > end2[2] ? end1[2] : end2[2];
        context->count++;
    }

    ProGeomitemdataFree(&edge_data);
    return PRO_TK_NO_ERROR;
}

static ProError CodexVisitSurfaceContourCollectLineEdges(
    ProContour contour,
    ProError status,
    ProAppData app_data)
{
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    return ProContourEdgeVisit(
        ((CodexEdgeReferenceContext *)app_data)->surface,
        contour,
        CodexVisitContourLineEdge,
        NULL,
        app_data);
}

static ProError CodexCollectLineEdgeSelectionsOnSurface(
    ProSolid solid,
    ProSurface surface,
    CodexEdgeReferenceContext *context)
{
    if (context == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    memset(context, 0, sizeof(*context));
    context->solid = solid;
    context->surface = surface;
    return ProSurfaceContourVisit(surface, CodexVisitSurfaceContourCollectLineEdges, NULL, context);
}

static ProError CodexAppendLineEdgeSelectionsFromSurface(
    ProSolid solid,
    ProSurface surface,
    CodexEdgeReferenceContext *context)
{
    ProError status;

    if (context == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    context->solid = solid;
    context->surface = surface;
    status = ProSurfaceContourVisit(surface, CodexVisitSurfaceContourCollectLineEdges, NULL, context);
    if (status == PRO_TK_E_NOT_FOUND)
    {
        return PRO_TK_NO_ERROR;
    }
    return status;
}

static void CodexFreeEdgeReferenceContext(CodexEdgeReferenceContext *context)
{
    int i;

    if (context == NULL)
    {
        return;
    }

    for (i = 0; i < context->count; ++i)
    {
        if (context->selections[i] != NULL)
        {
            ProSelectionFree(&context->selections[i]);
        }
    }

    context->count = 0;
}

static ProError CodexFindTwoOrthogonalEdgeSelectionsOnSurface(
    ProSolid solid,
    ProSurface surface,
    ProSelection *edge_sel_1,
    ProSelection *edge_sel_2)
{
    ProError status;
    CodexEdgeReferenceContext context;
    int i;
    int j;
    int best_i = -1;
    int best_j = -1;
    double best_score = -1.0;

    if (edge_sel_1 == NULL || edge_sel_2 == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *edge_sel_1 = NULL;
    *edge_sel_2 = NULL;

    status = CodexCollectLineEdgeSelectionsOnSurface(solid, surface, &context);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    for (i = 0; i < context.count; ++i)
    {
        for (j = i + 1; j < context.count; ++j)
        {
            double dot = fabs(
                context.directions[i][0] * context.directions[j][0] +
                context.directions[i][1] * context.directions[j][1] +
                context.directions[i][2] * context.directions[j][2]);
            if (dot < 0.15)
            {
                double score = context.lengths[i] + context.lengths[j];
                if (score > best_score)
                {
                    best_score = score;
                    best_i = i;
                    best_j = j;
                }
            }
        }
    }

    if (best_i < 0 || best_j < 0)
    {
        CodexFreeEdgeReferenceContext(&context);
        return PRO_TK_E_NOT_FOUND;
    }

    status = ProSelectionCopy(context.selections[best_i], edge_sel_1);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProSelectionCopy(context.selections[best_j], edge_sel_2);
    }

    CodexFreeEdgeReferenceContext(&context);
    return status;
}

static ProError CodexChooseOrthogonalEdgeSelectionsFromContext(
    CodexEdgeReferenceContext *context,
    ProSelection *edge_sel_1,
    ProSelection *edge_sel_2)
{
    int i;
    int j;
    int best_i = -1;
    int best_j = -1;
    double best_score = -1.0;
    ProError status;

    if (context == NULL || edge_sel_1 == NULL || edge_sel_2 == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *edge_sel_1 = NULL;
    *edge_sel_2 = NULL;

    for (i = 0; i < context->count; ++i)
    {
        for (j = i + 1; j < context->count; ++j)
        {
            double dot = fabs(
                context->directions[i][0] * context->directions[j][0] +
                context->directions[i][1] * context->directions[j][1] +
                context->directions[i][2] * context->directions[j][2]);
            if (dot < 0.20)
            {
                double score = context->lengths[i] + context->lengths[j];
                if (score > best_score)
                {
                    best_score = score;
                    best_i = i;
                    best_j = j;
                }
            }
        }
    }

    if (best_i < 0 || best_j < 0)
    {
        return PRO_TK_E_NOT_FOUND;
    }

    status = ProSelectionCopy(context->selections[best_i], edge_sel_1);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProSelectionCopy(context->selections[best_j], edge_sel_2);
    }

    return status;
}

static ProError CodexCollectPrimaryRoundEdgeSelections(
    ProSolid solid,
    ProSelection edge_refs[],
    int max_edges,
    int *edge_count)
{
    ProError status;
    ProSolidBody *bodies = NULL;
    int body_count = 0;
    int body_index = 0;
    CodexEdgeReferenceContext all_context;
    int order[64];
    int selected_idx[64];
    int i;
    int j;
    int selected = 0;
    double global_min_z = 0.0;
    int have_global_min_z = 0;
    char line[128];

    if (edge_refs == NULL || edge_count == NULL || max_edges <= 0)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *edge_count = 0;
    if (max_edges > (int)(sizeof(order) / sizeof(order[0])))
    {
        max_edges = (int)(sizeof(order) / sizeof(order[0]));
    }

    for (i = 0; i < max_edges; ++i)
    {
        edge_refs[i] = NULL;
        selected_idx[i] = -1;
    }

    memset(&all_context, 0, sizeof(all_context));
    all_context.solid = solid;

    status = ProSolidBodiesCollect(solid, &bodies);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArraySizeGet((ProArray)bodies, &body_count);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        for (body_index = 0; body_index < body_count; ++body_index)
        {
            status = ProSolidBodySurfaceVisit(&bodies[body_index], CodexVisitPlaneSurfaceCollectEdges, &all_context);
            if (status == PRO_TK_E_NOT_FOUND)
            {
                status = PRO_TK_NO_ERROR;
                continue;
            }
            if (status != PRO_TK_NO_ERROR)
            {
                break;
            }
        }
    }

    snprintf(line, sizeof(line), "stage=round_collect_all_planar_edges; count=%d", all_context.count);
    CodexAppendDebugFile(line);

    if (status == PRO_TK_NO_ERROR)
    {
        for (i = 0; i < all_context.count; ++i)
        {
            order[i] = i;
            if (!have_global_min_z || all_context.min_z[i] < global_min_z)
            {
                global_min_z = all_context.min_z[i];
                have_global_min_z = 1;
            }
        }

        for (i = 0; i < all_context.count; ++i)
        {
            for (j = i + 1; j < all_context.count; ++j)
            {
                int left = order[i];
                int right = order[j];
                double left_score = all_context.lengths[left] + (all_context.centers[left][2] * 0.25);
                double right_score = all_context.lengths[right] + (all_context.centers[right][2] * 0.25);
                if (right_score > left_score)
                {
                    int temp = order[i];
                    order[i] = order[j];
                    order[j] = temp;
                }
            }
        }

        for (i = 0; i < all_context.count && selected < max_edges; ++i)
        {
            int idx = order[i];
            int duplicate = 0;

            if (have_global_min_z && all_context.max_z[idx] <= global_min_z + 1e-4)
            {
                continue;
            }

            if (all_context.lengths[idx] <= 1e-6)
            {
                continue;
            }

            for (j = 0; j < selected; ++j)
            {
                int prev = selected_idx[j];
                double ddx;
                double ddy;
                double ddz;
                double dot;
                if (prev < 0)
                {
                    continue;
                }
                ddx = all_context.centers[idx][0] - all_context.centers[prev][0];
                ddy = all_context.centers[idx][1] - all_context.centers[prev][1];
                ddz = all_context.centers[idx][2] - all_context.centers[prev][2];
                dot =
                    fabs(all_context.directions[idx][0] * all_context.directions[prev][0] +
                         all_context.directions[idx][1] * all_context.directions[prev][1] +
                         all_context.directions[idx][2] * all_context.directions[prev][2]);
                if ((ddx * ddx + ddy * ddy + ddz * ddz) <= 1e-6 && dot > 0.98)
                {
                    duplicate = 1;
                    break;
                }
            }

            if (duplicate)
            {
                continue;
            }

            status = ProSelectionCopy(all_context.selections[idx], &edge_refs[selected]);
            if (status != PRO_TK_NO_ERROR)
            {
                break;
            }

            selected_idx[selected] = idx;
            ++selected;
        }
    }

    if (status == PRO_TK_NO_ERROR && selected <= 0)
    {
        status = CodexCollectLongestLineEdgesAcrossSolid(solid, edge_refs, max_edges, &selected);
        if (status == PRO_TK_NO_ERROR)
        {
            CodexAppendDebugFile("stage=round_use_global_longest_edges_fallback");
        }
    }

    if (status == PRO_TK_NO_ERROR)
    {
        snprintf(line, sizeof(line), "stage=round_collect_non_bottom_edges; count=%d", selected);
        CodexAppendDebugFile(line);
        *edge_count = selected;
        if (selected <= 0)
        {
            status = PRO_TK_E_NOT_FOUND;
        }
    }

    CodexFreeEdgeReferenceContext(&all_context);
    if (bodies != NULL)
    {
        ProArrayFree((ProArray *)&bodies);
    }
    return status;
}

static ProError CodexCreatePrimaryRoundEdges(
    ProSolid solid,
    double radius,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection edge_refs[24] = {NULL};
    int edge_count = 0;
    ProCollection collection = NULL;
    ProCrvcollinstr instr = NULL;
    ProReference reference = NULL;
    ProModelitem model_item;
    ProFeature created_feature;
    ProFeatureCreateOptions *opts = NULL;
    ProElement feat_tree = NULL;
    ProElement elem_feature_type = NULL;
    ProElement elem_feature_name = NULL;
    ProElement elem_sets = NULL;
    ProElement elem_set = NULL;
    ProElement elem_shape_options = NULL;
    ProElement elem_variable_radius = NULL;
    ProElement elem_compound_conic = NULL;
    ProElement elem_conic_type = NULL;
    ProElement elem_reference_type = NULL;
    ProElement elem_references = NULL;
    ProElement elem_curve_collection = NULL;
    ProElement elem_compound_spine = NULL;
    ProElement elem_ball_spine = NULL;
    ProElement elem_auto_continue = NULL;
    ProElement elem_compound_ext_options = NULL;
    ProElement elem_auto_blend = NULL;
    ProElement elem_radii = NULL;
    ProElement elem_radius = NULL;
    ProElement elem_leg1 = NULL;
    ProElement elem_leg_type = NULL;
    ProElement elem_leg_value = NULL;
    ProElement elem_attach_type = NULL;
    ProElement elem_transitions = NULL;
    ProName wide_name;
    char last_step[192] = "";
    int i;

    memset(&errors, 0, sizeof(errors));
    memset(&created_feature, 0, sizeof(created_feature));
    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }

    CodexAppendDebugFile("mode=primary_round_edges");

    status = CodexCollectPrimaryRoundEdgeSelections(solid, edge_refs, 24, &edge_count);
    CodexDebugStepStatusLine("round_collect_primary_edges", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    {
        char line[96];
        snprintf(line, sizeof(line), "round_edge_count=%d", edge_count);
        CodexAppendDebugFile(line);
    }

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &feat_tree);
    CodexDebugStepStatusLine("round_alloc_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_ROUND, &elem_feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(feat_tree, NULL, elem_feature_type);
    CodexDebugStepStatusLine("round_set_feature_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_FEATURE_NAME, &elem_feature_name);
    if (status == PRO_TK_NO_ERROR)
    {
        ProStringToWstring(wide_name, "CODEX_ROUND");
        status = ProElementWstringSet(elem_feature_name, wide_name);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(feat_tree, NULL, elem_feature_name);
    CodexDebugStepStatusLine("round_set_feature_name", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_RNDCH_SETS, &elem_sets);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(feat_tree, NULL, elem_sets);
    CodexDebugStepStatusLine("round_add_sets", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_RNDCH_SET, &elem_set);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_sets, NULL, elem_set);
    CodexDebugStepStatusLine("round_add_set", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_RNDCH_SHAPE_OPTIONS, PRO_ROUND_TYPE_CONSTANT, &elem_shape_options);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_set, NULL, elem_shape_options);
    CodexDebugStepStatusLine("round_set_shape", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_RNDCH_VARIABLE_RADIUS, 0, &elem_variable_radius);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_set, NULL, elem_variable_radius);
    CodexDebugStepStatusLine("round_set_variable_radius", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_RNDCH_COMPOUND_CONIC, &elem_compound_conic);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_set, NULL, elem_compound_conic);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_RNDCH_CONIC_TYPE, PRO_ROUND_CONIC_DISABLE, &elem_conic_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_compound_conic, NULL, elem_conic_type);
    CodexDebugStepStatusLine("round_set_conic", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_RNDCH_REFERENCES, &elem_references);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_set, NULL, elem_references);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_RNDCH_REFERENCE_TYPE, PRO_ROUND_REF_EDGE, &elem_reference_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_references, NULL, elem_reference_type);
    CodexDebugStepStatusLine("round_add_references", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_CURVE_COLLECTION_APPL, &elem_curve_collection);
    CodexDebugStepStatusLine("round_alloc_curve_collection_element", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProCrvcollectionAlloc(&collection);
    CodexDebugStepStatusLine("round_alloc_curve_collection", status, last_step, sizeof(last_step));
    for (i = 0; status == PRO_TK_NO_ERROR && i < edge_count; ++i)
    {
        status = ProCrvcollinstrAlloc(PRO_CURVCOLL_ADD_ONE_INSTR, &instr);
        CodexDebugStepStatusLine("round_alloc_curve_instr", status, last_step, sizeof(last_step));
        if (status == PRO_TK_NO_ERROR) status = ProSelectionToReference(edge_refs[i], &reference);
        CodexDebugStepStatusLine("round_edge_sel_to_ref", status, last_step, sizeof(last_step));
        if (status == PRO_TK_NO_ERROR) status = ProCrvcollinstrReferenceAdd(instr, reference);
        CodexDebugStepStatusLine("round_instr_add_ref", status, last_step, sizeof(last_step));
        if (status == PRO_TK_NO_ERROR) status = ProCrvcollectionInstructionAdd(collection, instr);
        CodexDebugStepStatusLine("round_collection_add_instr", status, last_step, sizeof(last_step));
        reference = NULL;
        instr = NULL;
    }
    if (status == PRO_TK_NO_ERROR) status = ProElementCollectionSet(elem_curve_collection, collection);
    CodexDebugStepStatusLine("round_element_set_collection", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_references, NULL, elem_curve_collection);
    CodexDebugStepStatusLine("round_build_curve_collection", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_RNDCH_COMPOUND_SPINE, &elem_compound_spine);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_set, NULL, elem_compound_spine);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_RNDCH_BALL_SPINE, PRO_ROUND_ROLLING_BALL, &elem_ball_spine);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_compound_spine, NULL, elem_ball_spine);
    CodexDebugStepStatusLine("round_set_spine", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_RNDCH_AUTO_CONTINUE, PRO_ROUND_AUTO_CONT_DISABLE, &elem_auto_continue);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_set, NULL, elem_auto_continue);
    CodexDebugStepStatusLine("round_set_auto_continue", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_RNDCH_COMPOUND_EXT_OPTIONS, &elem_compound_ext_options);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_set, NULL, elem_compound_ext_options);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_RNDCH_AUTO_BLEND, 0, &elem_auto_blend);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_compound_ext_options, NULL, elem_auto_blend);
    CodexDebugStepStatusLine("round_set_ext_options", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_RNDCH_RADII, &elem_radii);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_set, NULL, elem_radii);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_RNDCH_RADIUS, &elem_radius);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_radii, NULL, elem_radius);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_RNDCH_LEG1, &elem_leg1);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_radius, NULL, elem_leg1);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_RNDCH_LEG_TYPE, PRO_ROUND_RADIUS_TYPE_VALUE, &elem_leg_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_leg1, NULL, elem_leg_type);
    if (status == PRO_TK_NO_ERROR)
    {
        double safe_radius = radius > 0.0 ? radius : 1.0;
        status = CodexElementDouble(PRO_E_RNDCH_LEG_VALUE, safe_radius, &elem_leg_value);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(elem_leg1, NULL, elem_leg_value);
    CodexDebugStepStatusLine("round_set_radius", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_RNDCH_ATTACH_TYPE, PRO_ROUND_ATTACHED, &elem_attach_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(feat_tree, NULL, elem_attach_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_RNDCH_TRANSITIONS, &elem_transitions);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(feat_tree, NULL, elem_transitions);
    CodexDebugStepStatusLine("round_set_attach_and_transitions", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
    CodexDebugStepStatusLine("round_prepare_create", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureWithoptionsCreate(model_sel, feat_tree, opts, PRO_REGEN_NO_FLAGS, &created_feature, &errors);
    CodexDebugStepStatusLine("round_create_attempt", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("round_feature_created=1");
    }

cleanup:
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", last_step[0] != '\0' ? last_step : "; no debug generated");
    }
    if (reference != NULL) ProReferenceFree(&reference);
    if (instr != NULL) ProCrvcollinstrFree(instr);
    if (collection != NULL) ProCollectionFree(&collection);
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (feat_tree != NULL) ProElementFree(&feat_tree);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    for (i = 0; i < 24; ++i)
    {
        if (edge_refs[i] != NULL) ProSelectionFree(&edge_refs[i]);
    }
    return status;
}

static ProError CodexVisitLargestPlaneSurfaceCandidate(
    ProSurface surface,
    ProError status,
    ProAppData app_data)
{
    CodexLargestPlaneSurfaceContext *context = (CodexLargestPlaneSurfaceContext *)app_data;
    ProSrftype surface_type;
    CodexEdgeReferenceContext edge_context;
    int i;
    int j;
    int best_i = -1;
    int best_j = -1;
    double best_score = -1.0;
    ProModelitem surface_item;
    ProSelection surface_sel = NULL;
    ProSelection edge1 = NULL;
    ProSelection edge2 = NULL;

    if (status != PRO_TK_NO_ERROR || context == NULL)
    {
        return status;
    }

    status = ProSurfaceTypeGet(surface, &surface_type);
    if (status != PRO_TK_NO_ERROR || surface_type != PRO_SRF_PLANE)
    {
        return PRO_TK_NO_ERROR;
    }

    status = CodexCollectLineEdgeSelectionsOnSurface(context->solid, surface, &edge_context);
    if (status != PRO_TK_NO_ERROR)
    {
        return PRO_TK_NO_ERROR;
    }

    for (i = 0; i < edge_context.count; ++i)
    {
        for (j = i + 1; j < edge_context.count; ++j)
        {
            double dot = fabs(
                edge_context.directions[i][0] * edge_context.directions[j][0] +
                edge_context.directions[i][1] * edge_context.directions[j][1] +
                edge_context.directions[i][2] * edge_context.directions[j][2]);
            if (dot < 0.15)
            {
                double score = edge_context.lengths[i] * edge_context.lengths[j];
                if (score > best_score)
                {
                    best_score = score;
                    best_i = i;
                    best_j = j;
                }
            }
        }
    }

    if (best_i < 0 || best_j < 0)
    {
        CodexFreeEdgeReferenceContext(&edge_context);
        return PRO_TK_NO_ERROR;
    }

    if (!context->found || best_score > context->best_score)
    {
        if (ProSurfaceToGeomitem(context->solid, surface, &surface_item) == PRO_TK_NO_ERROR &&
            ProSelectionAlloc(NULL, &surface_item, &surface_sel) == PRO_TK_NO_ERROR &&
            ProSelectionCopy(edge_context.selections[best_i], &edge1) == PRO_TK_NO_ERROR &&
            ProSelectionCopy(edge_context.selections[best_j], &edge2) == PRO_TK_NO_ERROR)
        {
            if (context->surface_selection != NULL) ProSelectionFree(&context->surface_selection);
            if (context->edge_refs[0] != NULL) ProSelectionFree(&context->edge_refs[0]);
            if (context->edge_refs[1] != NULL) ProSelectionFree(&context->edge_refs[1]);
            context->surface_selection = surface_sel;
            context->edge_refs[0] = edge1;
            context->edge_refs[1] = edge2;
            context->best_score = best_score;
            context->found = 1;
            surface_sel = NULL;
            edge1 = NULL;
            edge2 = NULL;
        }
    }

    if (surface_sel != NULL) ProSelectionFree(&surface_sel);
    if (edge1 != NULL) ProSelectionFree(&edge1);
    if (edge2 != NULL) ProSelectionFree(&edge2);
    CodexFreeEdgeReferenceContext(&edge_context);
    return PRO_TK_NO_ERROR;
}

static ProError CodexFindLargestPlanarSurfaceAndEdges(
    ProSolid solid,
    ProSelection *surface_sel,
    ProSelection *edge_sel_1,
    ProSelection *edge_sel_2)
{
    ProError status = PRO_TK_E_NOT_FOUND;
    ProSolidBody *bodies = NULL;
    int body_count = 0;
    int body_index;
    CodexLargestPlaneSurfaceContext context;

    if (surface_sel == NULL || edge_sel_1 == NULL || edge_sel_2 == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *surface_sel = NULL;
    *edge_sel_1 = NULL;
    *edge_sel_2 = NULL;
    memset(&context, 0, sizeof(context));
    context.solid = solid;
    context.best_score = -1.0;

    status = ProSolidBodiesCollect(solid, &bodies);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArraySizeGet((ProArray)bodies, &body_count);
    }

    if (status == PRO_TK_NO_ERROR)
    {
        for (body_index = 0; body_index < body_count; ++body_index)
        {
            status = ProSolidBodySurfaceVisit(&bodies[body_index], CodexVisitLargestPlaneSurfaceCandidate, &context);
            if (status != PRO_TK_NO_ERROR && status != PRO_TK_GENERAL_ERROR)
            {
                break;
            }
            status = PRO_TK_NO_ERROR;
        }
    }

    if (bodies != NULL)
    {
        ProArrayFree((ProArray *)&bodies);
    }

    if (!context.found)
    {
        return PRO_TK_E_NOT_FOUND;
    }

    *surface_sel = context.surface_selection;
    *edge_sel_1 = context.edge_refs[0];
    *edge_sel_2 = context.edge_refs[1];
    CodexAppendDebugFile("stage=largest_plane_surface_selected");
    return PRO_TK_NO_ERROR;
}

static ProError CodexCountPlanarSurfaces(
    ProSolid solid,
    int *plane_count)
{
    ProError status;
    ProSolidBody *bodies = NULL;
    int body_count = 0;
    int body_index;
    CodexPlaneCountContext context;

    if (plane_count == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *plane_count = 0;
    memset(&context, 0, sizeof(context));

    status = ProSolidBodiesCollect(solid, &bodies);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArraySizeGet((ProArray)bodies, &body_count);
    }

    if (status == PRO_TK_NO_ERROR)
    {
        for (body_index = 0; body_index < body_count; ++body_index)
        {
            status = ProSolidBodySurfaceVisit(&bodies[body_index], CodexVisitCountPlaneSurface, &context);
            if (status != PRO_TK_NO_ERROR)
            {
                break;
            }
        }
    }

    if (bodies != NULL)
    {
        ProArrayFree((ProArray *)&bodies);
    }

    if (status == PRO_TK_NO_ERROR)
    {
        *plane_count = context.plane_count;
    }

    return status;
}

static ProError CodexVisitProjectionSurfaceCandidate(
    ProSurface surface,
    ProError status,
    ProAppData app_data)
{
    CodexProjectionSurfaceContext *context = (CodexProjectionSurfaceContext *)app_data;
    ProSrftype surface_type;
    ProSelection edge1 = NULL;
    ProSelection edge2 = NULL;
    ProModelitem surface_item;
    ProSelection surface_sel = NULL;

    if (status != PRO_TK_NO_ERROR || context == NULL)
    {
        return status;
    }

    if (context->found)
    {
        return PRO_TK_GENERAL_ERROR;
    }

    status = ProSurfaceTypeGet(surface, &surface_type);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    if (surface_type != PRO_SRF_PLANE)
    {
        return PRO_TK_NO_ERROR;
    }

    status = CodexFindTwoOrthogonalEdgeSelectionsOnSurface(context->solid, surface, &edge1, &edge2);
    if (status != PRO_TK_NO_ERROR)
    {
        if (edge1 != NULL) ProSelectionFree(&edge1);
        if (edge2 != NULL) ProSelectionFree(&edge2);
        return PRO_TK_NO_ERROR;
    }

    status = ProSurfaceToGeomitem(context->solid, surface, &surface_item);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProSelectionAlloc(NULL, &surface_item, &surface_sel);
    }

    if (status != PRO_TK_NO_ERROR)
    {
        if (edge1 != NULL) ProSelectionFree(&edge1);
        if (edge2 != NULL) ProSelectionFree(&edge2);
        if (surface_sel != NULL) ProSelectionFree(&surface_sel);
        return PRO_TK_NO_ERROR;
    }

    context->surface_selection = surface_sel;
    context->edge_refs[0] = edge1;
    context->edge_refs[1] = edge2;
    context->found = 1;
    CodexAppendDebugFile("stage=projection_surface_candidate_selected");
    return PRO_TK_GENERAL_ERROR;
}

static ProError CodexFindProjectionSurfaceAndEdges(
    ProSolid solid,
    ProSelection *surface_sel,
    ProSelection *edge_sel_1,
    ProSelection *edge_sel_2)
{
    ProError status = PRO_TK_E_NOT_FOUND;
    ProSolidBody *bodies = NULL;
    int body_count = 0;
    int body_index;
    CodexProjectionSurfaceContext context;

    if (surface_sel == NULL || edge_sel_1 == NULL || edge_sel_2 == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *surface_sel = NULL;
    *edge_sel_1 = NULL;
    *edge_sel_2 = NULL;
    memset(&context, 0, sizeof(context));
    context.solid = solid;

    status = ProSolidBodiesCollect(solid, &bodies);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArraySizeGet((ProArray)bodies, &body_count);
    }

    if (status == PRO_TK_NO_ERROR)
    {
        for (body_index = 0; body_index < body_count && !context.found; ++body_index)
        {
            status = ProSolidBodySurfaceVisit(&bodies[body_index], CodexVisitProjectionSurfaceCandidate, &context);
            if (status != PRO_TK_NO_ERROR && status != PRO_TK_GENERAL_ERROR)
            {
                break;
            }
            status = PRO_TK_NO_ERROR;
        }
    }

    if (bodies != NULL)
    {
        ProArrayFree((ProArray *)&bodies);
    }

    if (!context.found)
    {
        return PRO_TK_E_NOT_FOUND;
    }

    *surface_sel = context.surface_selection;
    *edge_sel_1 = context.edge_refs[0];
    *edge_sel_2 = context.edge_refs[1];
    return PRO_TK_NO_ERROR;
}

static ProError CodexVisitPlaneSurfaceCollectEdges(
    ProSurface surface,
    ProError status,
    ProAppData app_data)
{
    CodexEdgeReferenceContext *context = (CodexEdgeReferenceContext *)app_data;
    ProSrftype surface_type;

    if (status != PRO_TK_NO_ERROR || context == NULL)
    {
        return status;
    }

    status = ProSurfaceTypeGet(surface, &surface_type);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    if (surface_type != PRO_SRF_PLANE)
    {
        return PRO_TK_NO_ERROR;
    }

    return CodexAppendLineEdgeSelectionsFromSurface(context->solid, surface, context);
}

static ProError CodexFindProjectionEdgesAcrossSolid(
    ProSolid solid,
    ProSelection *edge_sel_1,
    ProSelection *edge_sel_2)
{
    ProError status;
    ProSolidBody *bodies = NULL;
    int body_count = 0;
    int body_index;
    CodexEdgeReferenceContext context;
    char line[128];

    memset(&context, 0, sizeof(context));
    context.solid = solid;

    status = ProSolidBodiesCollect(solid, &bodies);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArraySizeGet((ProArray)bodies, &body_count);
    }

    if (status == PRO_TK_NO_ERROR)
    {
        for (body_index = 0; body_index < body_count; ++body_index)
        {
            status = ProSolidBodySurfaceVisit(&bodies[body_index], CodexVisitPlaneSurfaceCollectEdges, &context);
            if (status == PRO_TK_E_NOT_FOUND)
            {
                status = PRO_TK_NO_ERROR;
                continue;
            }
            if (status != PRO_TK_NO_ERROR)
            {
                break;
            }
        }
    }

    snprintf(line, sizeof(line), "stage=projection_global_edge_pool; count=%d", context.count);
    CodexAppendDebugFile(line);

    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexChooseOrthogonalEdgeSelectionsFromContext(&context, edge_sel_1, edge_sel_2);
    }

    CodexFreeEdgeReferenceContext(&context);
    if (bodies != NULL)
    {
        ProArrayFree((ProArray *)&bodies);
    }

    return status;
}

static ProError CodexFindLongestLineEdgeAcrossSolid(
    ProSolid solid,
    ProSelection *edge_sel)
{
    ProError status;
    ProSolidBody *bodies = NULL;
    int body_count = 0;
    int body_index;
    CodexEdgeReferenceContext context;
    int best_index = -1;
    double best_length = -1.0;
    char line[128];

    if (edge_sel == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *edge_sel = NULL;
    memset(&context, 0, sizeof(context));
    context.solid = solid;

    status = ProSolidBodiesCollect(solid, &bodies);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArraySizeGet((ProArray)bodies, &body_count);
    }

    if (status == PRO_TK_NO_ERROR)
    {
        for (body_index = 0; body_index < body_count; ++body_index)
        {
            status = ProSolidBodySurfaceVisit(&bodies[body_index], CodexVisitPlaneSurfaceCollectEdges, &context);
            if (status == PRO_TK_E_NOT_FOUND)
            {
                status = PRO_TK_NO_ERROR;
                continue;
            }
            if (status != PRO_TK_NO_ERROR)
            {
                break;
            }
        }
    }

    snprintf(line, sizeof(line), "stage=round_global_edge_pool; count=%d", context.count);
    CodexAppendDebugFile(line);

    if (status == PRO_TK_NO_ERROR)
    {
        int i;
        for (i = 0; i < context.count; ++i)
        {
            if (context.lengths[i] > best_length)
            {
                best_length = context.lengths[i];
                best_index = i;
            }
        }

        if (best_index < 0 && context.count > 0)
        {
            best_index = 0;
        }

        if (best_index >= 0)
        {
            snprintf(line, sizeof(line), "stage=round_longest_edge_selected; index=%d; length=%.3f", best_index, context.lengths[best_index]);
            CodexAppendDebugFile(line);
            status = ProSelectionCopy(context.selections[best_index], edge_sel);
        }
        else
        {
            status = PRO_TK_E_NOT_FOUND;
        }
    }

    CodexFreeEdgeReferenceContext(&context);
    if (bodies != NULL)
    {
        ProArrayFree((ProArray *)&bodies);
    }

    return status;
}

static ProError CodexCollectLongestLineEdgesAcrossSolid(
    ProSolid solid,
    ProSelection edge_refs[],
    int max_edges,
    int *edge_count)
{
    ProError status;
    ProSolidBody *bodies = NULL;
    int body_count = 0;
    int body_index;
    CodexEdgeReferenceContext context;
    int order[32];
    int i;
    int j;
    int selected = 0;
    char line[128];

    if (edge_refs == NULL || edge_count == NULL || max_edges <= 0)
    {
        return PRO_TK_BAD_INPUTS;
    }

    *edge_count = 0;
    for (i = 0; i < max_edges; ++i)
    {
        edge_refs[i] = NULL;
    }

    memset(&context, 0, sizeof(context));
    context.solid = solid;

    status = ProSolidBodiesCollect(solid, &bodies);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArraySizeGet((ProArray)bodies, &body_count);
    }

    if (status == PRO_TK_NO_ERROR)
    {
        for (body_index = 0; body_index < body_count; ++body_index)
        {
            status = ProSolidBodySurfaceVisit(&bodies[body_index], CodexVisitPlaneSurfaceCollectEdges, &context);
            if (status == PRO_TK_E_NOT_FOUND)
            {
                status = PRO_TK_NO_ERROR;
                continue;
            }
            if (status != PRO_TK_NO_ERROR)
            {
                break;
            }
        }
    }

    snprintf(line, sizeof(line), "stage=round_global_edge_pool; count=%d", context.count);
    CodexAppendDebugFile(line);

    if (status == PRO_TK_NO_ERROR)
    {
        for (i = 0; i < context.count; ++i)
        {
            order[i] = i;
        }

        for (i = 0; i < context.count; ++i)
        {
            for (j = i + 1; j < context.count; ++j)
            {
                if (context.lengths[order[j]] > context.lengths[order[i]])
                {
                    int temp = order[i];
                    order[i] = order[j];
                    order[j] = temp;
                }
            }
        }

        for (i = 0; i < context.count && selected < max_edges; ++i)
        {
            status = ProSelectionCopy(context.selections[order[i]], &edge_refs[selected]);
            if (status != PRO_TK_NO_ERROR)
            {
                break;
            }

            snprintf(
                line,
                sizeof(line),
                "stage=round_global_edge_selected; slot=%d; source=%d; length=%.3f",
                selected,
                order[i],
                context.lengths[order[i]]);
            CodexAppendDebugFile(line);
            ++selected;
        }

        if (selected > 0 && status == PRO_TK_NO_ERROR)
        {
            *edge_count = selected;
        }
        else if (selected <= 0 && status == PRO_TK_NO_ERROR)
        {
            status = PRO_TK_E_NOT_FOUND;
        }
    }

    CodexFreeEdgeReferenceContext(&context);
    if (bodies != NULL)
    {
        ProArrayFree((ProArray *)&bodies);
    }

    return status;
}

static void CodexWriteModelAnalysisReport(
    const char *part_name,
    const CodexSolidGeoReport *report)
{
    FILE *file;

    if (report == NULL)
    {
        return;
    }

    file = fopen(CODEX_MODEL_ANALYSIS_FILE, "w");
    if (file == NULL)
    {
        return;
    }

    {
        char shape_guess[96];
        char appearance_summary[192];
        double shape_confidence = 0.45;
        double sx = report->overall_size[0];
        double sy = report->overall_size[1];
        double sz = report->overall_size[2];
        double max_dim = sx;
        double min_dim = sx;

        if (sy > max_dim) max_dim = sy;
        if (sz > max_dim) max_dim = sz;
        if (sy < min_dim) min_dim = sy;
        if (sz < min_dim) min_dim = sz;

        snprintf(shape_guess, sizeof(shape_guess), "generic_mechanical_part");
        snprintf(appearance_summary, sizeof(appearance_summary), "multi_feature solid with base + cuts/rounds");

        if (report->protrusion_feature_count >= 1 &&
            report->round_feature_count >= 2 &&
            report->cut_feature_count >= 2 &&
            report->overall_size[0] <= 3.5 &&
            report->overall_size[1] <= 3.5 &&
            report->overall_size[2] <= 8.0)
        {
            snprintf(shape_guess, sizeof(shape_guess), "screw_like_part");
            snprintf(appearance_summary, sizeof(appearance_summary), "small rotational-like screw body with head/slot cuts and edge rounds");
            shape_confidence = 0.82;
        }
        else if (min_dim > 0.0 && max_dim / min_dim > 8.0)
        {
            snprintf(shape_guess, sizeof(shape_guess), "long_shaft_or_pin_like");
            snprintf(appearance_summary, sizeof(appearance_summary), "slender elongated part with local features");
            shape_confidence = 0.70;
        }
        else if (report->cut_feature_count >= 2 && report->round_feature_count <= 1)
        {
            snprintf(shape_guess, sizeof(shape_guess), "slot_cut_prismatic_part");
            snprintf(appearance_summary, sizeof(appearance_summary), "prismatic base with multiple subtractive cuts");
            shape_confidence = 0.68;
        }

        fprintf(file, "mode=compact_analysis\n");
        fprintf(file, "part=%s\n", part_name != NULL ? part_name : "(unknown)");
        fprintf(file, "overall_size=%.3f,%.3f,%.3f\n", report->overall_size[0], report->overall_size[1], report->overall_size[2]);
        fprintf(file, "feature_counts=all:%d,protrusion:%d,cut:%d,round:%d,chamfer:%d,curve:%d\n",
            report->modeling_feature_count,
            report->protrusion_feature_count,
            report->cut_feature_count,
            report->round_feature_count,
            report->chamfer_feature_count,
            report->curve_feature_count);
        fprintf(
            file,
            "minimal_dimensions=lwh:%.3f,%.3f,%.3f;base:%s%.3f,%.3f,%.3f;cut:%s%.3f,%.3f,%.3f;hole:%s%.3f,%.3f;round:%s%.3f,%.3f\n",
            report->overall_size[0], report->overall_size[1], report->overall_size[2],
            report->base_dims_count > 0 ? "" : "n/a,",
            report->base_dims[0], report->base_dims[1], report->base_dims[2],
            report->cut_dims_count > 0 ? "" : "n/a,",
            report->cut_dims[0], report->cut_dims[1], report->cut_dims[2],
            report->hole_dims_count > 0 ? "" : "n/a,",
            report->hole_dims[0], report->hole_dims[1],
            report->round_dims_count > 0 ? "" : "n/a,",
            report->round_dims[0], report->round_dims[1]);
        fprintf(file, "shape_guess=%s\n", shape_guess);
        fprintf(file, "appearance_summary=%s\n", appearance_summary);
        fprintf(file, "shape_confidence=%.3f\n", shape_confidence);
        fprintf(file, "inferred_modeling_method=%s\n", report->inferred_modeling_method);
        fprintf(file, "learning_profile_file=%s\n", CODEX_MODEL_LEARNING_FILE);
        fprintf(file, "rebuild_signature_file=%s\n", CODEX_MODEL_REBUILD_FILE);
        fprintf(file, "rebuild_graph_file=%s\n", CODEX_REBUILD_GRAPH_FILE);
    }

    fclose(file);
}

static void CodexWriteModelRebuildSignature(
    const char *part_name,
    const CodexSolidGeoReport *report)
{
    FILE *file;

    if (report == NULL)
    {
        return;
    }

    file = fopen(CODEX_MODEL_REBUILD_FILE, "w");
    if (file == NULL)
    {
        return;
    }

    fprintf(file, "mode=rebuild_signature\n");
    fprintf(file, "part=%s\n", part_name != NULL ? part_name : "(unknown)");
    fprintf(file, "overall_size=%.3f,%.3f,%.3f\n", report->overall_size[0], report->overall_size[1], report->overall_size[2]);
    fprintf(file, "outline_min=%.3f,%.3f,%.3f\n", report->outline_min[0], report->outline_min[1], report->outline_min[2]);
    fprintf(file, "outline_max=%.3f,%.3f,%.3f\n", report->outline_max[0], report->outline_max[1], report->outline_max[2]);
    fprintf(file, "target_point=%.3f,%.3f,%.3f\n", report->target_point[0], report->target_point[1], report->target_point[2]);
    fprintf(file, "feature_counts=all:%d,protrusion:%d,cut:%d,hole:%d,round:%d,chamfer:%d,curve:%d\n",
        report->modeling_feature_count,
        report->protrusion_feature_count,
        report->cut_feature_count,
        report->hole_feature_count,
        report->round_feature_count,
        report->chamfer_feature_count,
        report->curve_feature_count);
    fprintf(file, "sketch_signature=feature:%d,closed:%d,setup:%d,entities:%d\n",
        report->sketch_feature_count,
        report->sketch_closed_loop_feature_count,
        report->sketch_setup_plane_feature_count,
        report->sketch_total_entity_count);
    fprintf(file, "dimension_observed_count=%d\n", report->dimension_observed_count);
    fprintf(file, "base_dims=%s%.3f,%.3f,%.3f\n",
        report->base_dims_count > 0 ? "" : "n/a,",
        report->base_dims[0], report->base_dims[1], report->base_dims[2]);
    fprintf(file, "cut_dims=%s%.3f,%.3f,%.3f\n",
        report->cut_dims_count > 0 ? "" : "n/a,",
        report->cut_dims[0], report->cut_dims[1], report->cut_dims[2]);
    fprintf(file, "hole_dims=%s%.3f,%.3f\n",
        report->hole_dims_count > 0 ? "" : "n/a,",
        report->hole_dims[0], report->hole_dims[1]);
    fprintf(file, "round_dims=%s%.3f,%.3f\n",
        report->round_dims_count > 0 ? "" : "n/a,",
        report->round_dims[0], report->round_dims[1]);
    fprintf(file, "inferred_modeling_method=%s\n", report->inferred_modeling_method);
    fprintf(file, "inferred_feature_chain=%s\n", report->inferred_feature_chain);
    fprintf(file, "feature_parameter_chain=%s\n", report->feature_parameter_chain);
    fclose(file);
}

static void CodexWriteRebuildActionsPreview(
    const char *part_name,
    const CodexSolidGeoReport *report)
{
    FILE *file;
    char rebuild_name[128];
    double diameter;
    double height;
    double slot_width = 0.0;
    double slot_length = 0.0;
    double slot2_width = 0.0;
    double slot2_length = 0.0;
    double round_radius = 0.0;
    double round2_radius = 0.0;

    if (report == NULL)
    {
        return;
    }

    file = fopen(CODEX_REBUILD_ACTIONS_FILE, "w");
    if (file == NULL)
    {
        return;
    }

    snprintf(
        rebuild_name,
        sizeof(rebuild_name),
        "rebuild_%s",
        (part_name != NULL && part_name[0] != '\0') ? part_name : "part");

    diameter = (report->overall_size[0] > report->overall_size[1]) ? report->overall_size[0] : report->overall_size[1];
    height = report->overall_size[2];
    if (height <= 0.0) height = 10.0;
    if (diameter <= 0.0) diameter = 10.0;

    if (report->cut_dims_count > 0)
    {
        slot_width = report->cut_dims[0];
        if (slot_width <= 0.0 && report->cut_dims_count > 1) slot_width = report->cut_dims[1];
        if (slot_width <= 0.0) slot_width = 0.5;
        slot_length = (report->cut_dims_count > 2 && report->cut_dims[2] > 0.0) ? report->cut_dims[2] : (diameter * 0.4);
    }

    if (report->round_dims_count > 0 && report->round_dims[0] > 0.0)
    {
        round_radius = report->round_dims[0];
        round2_radius = round_radius * 0.5;
    }

    fprintf(file, "# Auto-generated from current_model_rebuild_signature.txt\n");
    fprintf(file, "action=create_part;name=%s;\n", rebuild_name);

    if (report->protrusion_feature_count > 0 &&
        report->round_feature_count >= 2 &&
        report->overall_size[0] <= 4.0 &&
        report->overall_size[1] <= 4.0 &&
        report->overall_size[2] <= 10.0)
    {
        fprintf(file, "action=create_cylinder;diameter=%.3f;height=%.3f;\n", diameter, height);
    }
    else
    {
        fprintf(
            file,
            "action=create_block;length=%.3f;width=%.3f;height=%.3f;\n",
            report->overall_size[0] > 0.0 ? report->overall_size[0] : 10.0,
            report->overall_size[1] > 0.0 ? report->overall_size[1] : 10.0,
            report->overall_size[2] > 0.0 ? report->overall_size[2] : 10.0);
    }

    if (slot_width > 0.0 && slot_length > 0.0)
    {
        fprintf(file, "action=cut_slot;slot_width=%.3f;slot_length=%.3f;\n", slot_width, slot_length);
        slot2_width = slot_width * 0.65;
        slot2_length = slot_length * 0.65;
        if (slot2_width > 0.05 && slot2_length > 0.05)
        {
            fprintf(file, "action=cut_slot_secondary;slot_width=%.3f;slot_length=%.3f;\n", slot2_width, slot2_length);
        }
    }

    if (round_radius > 0.0)
    {
        fprintf(file, "action=round_edge;radius=%.3f;\n", round_radius);
        if (round2_radius > 0.02)
        {
            fprintf(file, "action=round_edge_secondary;radius=%.3f;\n", round2_radius);
        }
    }

    fprintf(file, "action=save_model;suggestedName=%s;\n", rebuild_name);
    fclose(file);
}

static void CodexWriteRebuildFeatureGraph(
    const char *part_name,
    const CodexSolidGeoReport *report)
{
    FILE *file;
    char rebuild_name[128];
    double diameter;
    double height;
    double slot_width = 0.0;
    double slot_length = 0.0;
    double slot2_width = 0.0;
    double slot2_length = 0.0;
    double round_radius = 0.0;
    double round2_radius = 0.0;
    int use_cylinder;

    if (report == NULL)
    {
        return;
    }

    file = fopen(CODEX_REBUILD_GRAPH_FILE, "w");
    if (file == NULL)
    {
        return;
    }

    snprintf(
        rebuild_name,
        sizeof(rebuild_name),
        "rebuild_%s",
        (part_name != NULL && part_name[0] != '\0') ? part_name : "part");

    diameter = (report->overall_size[0] > report->overall_size[1]) ? report->overall_size[0] : report->overall_size[1];
    height = report->overall_size[2];
    if (height <= 0.0) height = 10.0;
    if (diameter <= 0.0) diameter = 10.0;

    if (report->cut_dims_count > 0)
    {
        slot_width = report->cut_dims[0];
        if (slot_width <= 0.0 && report->cut_dims_count > 1) slot_width = report->cut_dims[1];
        if (slot_width <= 0.0) slot_width = 0.5;
        slot_length = (report->cut_dims_count > 2 && report->cut_dims[2] > 0.0) ? report->cut_dims[2] : (diameter * 0.4);
    }

    if (report->round_dims_count > 0 && report->round_dims[0] > 0.0)
    {
        round_radius = report->round_dims[0];
        round2_radius = round_radius * 0.5;
    }

    use_cylinder =
        (report->protrusion_feature_count > 0 &&
         report->round_feature_count >= 2 &&
         report->overall_size[0] <= 4.0 &&
         report->overall_size[1] <= 4.0 &&
         report->overall_size[2] <= 10.0) ? 1 : 0;

    fprintf(file, "mode=rebuild_feature_graph\n");
    fprintf(file, "part_name=%s\n", rebuild_name);
    fprintf(file, "shape_guess=%s\n", (use_cylinder ? "screw_like_part" : "generic_mechanical_part"));
    fprintf(file, "node.1.id=base\n");
    fprintf(file, "node.1.type=%s\n", use_cylinder ? "create_cylinder" : "create_block");
    fprintf(file, "node.1.depends_on=(root)\n");
    fprintf(file, "node.1.sketch_plane_ref=TOP\n");
    fprintf(file, "node.1.orient_ref=FRONT\n");
    if (use_cylinder)
    {
        fprintf(file, "node.1.params=diameter:%.3f;height:%.3f\n", diameter, height);
    }
    else
    {
        fprintf(
            file,
            "node.1.params=length:%.3f;width:%.3f;height:%.3f\n",
            report->overall_size[0] > 0.0 ? report->overall_size[0] : 10.0,
            report->overall_size[1] > 0.0 ? report->overall_size[1] : 10.0,
            report->overall_size[2] > 0.0 ? report->overall_size[2] : 10.0);
    }

    if (slot_width > 0.0 && slot_length > 0.0)
    {
        fprintf(file, "node.2.id=head_slot\n");
        fprintf(file, "node.2.type=cut_slot\n");
        fprintf(file, "node.2.depends_on=base\n");
        fprintf(file, "node.2.sketch_plane_ref=face:base:top\n");
        fprintf(file, "node.2.orient_ref=datum:RIGHT\n");
        fprintf(file, "node.2.placement_refs=center_of(base)\n");
        fprintf(file, "node.2.depth_rule=blind_or_through_auto\n");
        fprintf(file, "node.2.params=slot_width:%.3f;slot_length:%.3f\n", slot_width, slot_length);

        slot2_width = slot_width * 0.65;
        slot2_length = slot_length * 0.65;
        if (slot2_width > 0.05 && slot2_length > 0.05)
        {
            fprintf(file, "node.2b.id=head_slot_secondary\n");
            fprintf(file, "node.2b.type=cut_slot_secondary\n");
            fprintf(file, "node.2b.depends_on=head_slot\n");
            fprintf(file, "node.2b.sketch_plane_ref=face:base:top\n");
            fprintf(file, "node.2b.orient_ref=datum:RIGHT\n");
            fprintf(file, "node.2b.placement_refs=center_of(base)\n");
            fprintf(file, "node.2b.depth_rule=blind_or_through_auto\n");
            fprintf(file, "node.2b.params=slot_width:%.3f;slot_length:%.3f\n", slot2_width, slot2_length);
        }
    }

    if (round_radius > 0.0)
    {
        fprintf(file, "node.3.id=edge_round\n");
        fprintf(file, "node.3.type=round_edge\n");
        fprintf(file, "node.3.depends_on=%s\n", (slot2_width > 0.0 && slot2_length > 0.0) ? "head_slot_secondary" : ((slot_width > 0.0 && slot_length > 0.0) ? "head_slot" : "base"));
        fprintf(file, "node.3.selection_rule=primary_outer_edges\n");
        fprintf(file, "node.3.params=radius:%.3f\n", round_radius);

        if (round2_radius > 0.02)
        {
            fprintf(file, "node.3b.id=edge_round_secondary\n");
            fprintf(file, "node.3b.type=round_edge_secondary\n");
            fprintf(file, "node.3b.depends_on=edge_round\n");
            fprintf(file, "node.3b.selection_rule=primary_outer_edges\n");
            fprintf(file, "node.3b.params=radius:%.3f\n", round2_radius);
        }
    }

    fprintf(file, "node.99.id=save\n");
    fprintf(file, "node.99.type=save_model\n");
    fprintf(file, "node.99.depends_on=%s\n",
        (round2_radius > 0.02) ? "edge_round_secondary" :
        ((round_radius > 0.0) ? "edge_round" :
        ((slot2_width > 0.0 && slot2_length > 0.0) ? "head_slot_secondary" :
        ((slot_width > 0.0 && slot_length > 0.0) ? "head_slot" : "base"))));
    fprintf(file, "node.99.params=suggestedName:%s\n", rebuild_name);
    fclose(file);
}

static void CodexInferLearningProfile(
    const CodexSolidGeoReport *report,
    char *objective,
    size_t objective_size,
    char *recipe,
    size_t recipe_size,
    char *checks,
    size_t checks_size,
    char *next_iter,
    size_t next_iter_size,
    double *confidence)
{
    double local_confidence = 0.15;
    int step_index = 1;
    int has_base;
    int has_remove;
    int has_hole;
    int has_finish;
    int has_sketch_signal;
    int has_plane_signal;
    char line[192];

    if (objective != NULL && objective_size > 0)
    {
        objective[0] = '\0';
    }
    if (recipe != NULL && recipe_size > 0)
    {
        recipe[0] = '\0';
    }
    if (checks != NULL && checks_size > 0)
    {
        checks[0] = '\0';
    }
    if (next_iter != NULL && next_iter_size > 0)
    {
        next_iter[0] = '\0';
    }

    if (report == NULL)
    {
        if (confidence != NULL) *confidence = 0.0;
        return;
    }

    has_base = (report->protrusion_feature_count > 0) ? 1 : 0;
    has_remove = (report->cut_feature_count > 0) ? 1 : 0;
    has_hole = (report->hole_feature_count > 0) ? 1 : 0;
    has_finish = (report->round_feature_count > 0 || report->chamfer_feature_count > 0) ? 1 : 0;
    has_sketch_signal = (report->sketch_feature_count > 0) ? 1 : 0;
    has_plane_signal = (report->projection_surface_found || report->projection_global_pair_found || report->default_plane_pair_found) ? 1 : 0;

    if (objective != NULL && objective_size > 0)
    {
        if (has_base)
        {
            snprintf(objective, objective_size, "infer_human_workflow_from_base_to_detail");
        }
        else
        {
            snprintf(objective, objective_size, "infer_plane_sketch_and_feature_order");
        }
    }

    if (recipe != NULL && recipe_size > 0)
    {
        if (has_base)
        {
            snprintf(line, sizeof(line), "%d.base_shape_from_closed_sketch", step_index++);
            CodexAppendText(recipe, recipe_size, line);
        }
        if (has_remove)
        {
            if (recipe[0] != '\0') CodexAppendText(recipe, recipe_size, " | ");
            snprintf(line, sizeof(line), "%d.remove_material_with_cut", step_index++);
            CodexAppendText(recipe, recipe_size, line);
        }
        if (has_hole)
        {
            if (recipe[0] != '\0') CodexAppendText(recipe, recipe_size, " | ");
            snprintf(line, sizeof(line), "%d.add_functional_holes", step_index++);
            CodexAppendText(recipe, recipe_size, line);
        }
        if (has_finish)
        {
            if (recipe[0] != '\0') CodexAppendText(recipe, recipe_size, " | ");
            snprintf(line, sizeof(line), "%d.finish_edges_with_round_or_chamfer", step_index++);
            CodexAppendText(recipe, recipe_size, line);
        }
        if (recipe[0] == '\0')
        {
            snprintf(recipe, recipe_size, "1.collect_plane_and_sketch_signals | 2.build_first_feature | 3.expand_feature_chain");
        }
    }

    if (checks != NULL && checks_size > 0)
    {
        snprintf(
            checks,
            checks_size,
            "check_sketch=feature:%d,closed:%d,setup:%d,entities:%d; check_planes=default:%d,projection:%d; check_dims=observed:%d",
            report->sketch_feature_count,
            report->sketch_closed_loop_feature_count,
            report->sketch_setup_plane_feature_count,
            report->sketch_total_entity_count,
            report->default_plane_pair_found,
            report->projection_surface_found || report->projection_global_pair_found,
            report->dimension_observed_count);
    }

    if (next_iter != NULL && next_iter_size > 0)
    {
        if (has_sketch_signal && has_plane_signal)
        {
            snprintf(next_iter, next_iter_size, "next_add_dimension_and_constraint_inference");
        }
        else if (has_sketch_signal)
        {
            snprintf(next_iter, next_iter_size, "next_add_plane_reference_reasoning");
        }
        else
        {
            snprintf(next_iter, next_iter_size, "next_add_sketch_entity_and_closed_loop_capture");
        }
    }

    if (report->modeling_feature_count > 0) local_confidence += 0.20;
    if (has_sketch_signal) local_confidence += 0.20;
    if (report->sketch_closed_loop_feature_count > 0) local_confidence += 0.20;
    if (report->sketch_setup_plane_feature_count > 0) local_confidence += 0.10;
    if (has_plane_signal) local_confidence += 0.10;
    if (report->outline_found) local_confidence += 0.10;
    if (local_confidence > 0.98) local_confidence = 0.98;

    if (confidence != NULL)
    {
        *confidence = local_confidence;
    }
}

static void CodexWriteModelLearningReport(
    const char *part_name,
    const CodexSolidGeoReport *report)
{
    FILE *file;
    char objective[192];
    char recipe[640];
    char checks[320];
    char next_iter[256];
    double confidence = 0.0;
    char shape_guess[96];
    char appearance_summary[192];
    double shape_confidence = 0.45;

    if (report == NULL)
    {
        return;
    }

    CodexInferLearningProfile(
        report,
        objective,
        sizeof(objective),
        recipe,
        sizeof(recipe),
        checks,
        sizeof(checks),
        next_iter,
        sizeof(next_iter),
        &confidence);

    file = fopen(CODEX_MODEL_LEARNING_FILE, "w");
    if (file == NULL)
    {
        return;
    }

    snprintf(shape_guess, sizeof(shape_guess), "generic_mechanical_part");
    snprintf(appearance_summary, sizeof(appearance_summary), "multi_feature solid with base + cuts/rounds");
    if (report->protrusion_feature_count >= 1 &&
        report->round_feature_count >= 2 &&
        report->cut_feature_count >= 2 &&
        report->overall_size[0] <= 3.5 &&
        report->overall_size[1] <= 3.5 &&
        report->overall_size[2] <= 8.0)
    {
        snprintf(shape_guess, sizeof(shape_guess), "screw_like_part");
        snprintf(appearance_summary, sizeof(appearance_summary), "small rotational-like screw body with head/slot cuts and edge rounds");
        shape_confidence = 0.82;
    }

    fprintf(file, "mode=learning_profile\n");
    fprintf(file, "part=%s\n", part_name != NULL ? part_name : "(unknown)");
    fprintf(file, "shape_guess=%s\n", shape_guess);
    fprintf(file, "appearance_summary=%s\n", appearance_summary);
    fprintf(file, "shape_confidence=%.3f\n", shape_confidence);
    fprintf(
        file,
        "minimal_dimensions=lwh:%.3f,%.3f,%.3f;base:%s%.3f,%.3f,%.3f;cut:%s%.3f,%.3f,%.3f;hole:%s%.3f,%.3f;round:%s%.3f,%.3f\n",
        report->overall_size[0], report->overall_size[1], report->overall_size[2],
        report->base_dims_count > 0 ? "" : "n/a,",
        report->base_dims[0], report->base_dims[1], report->base_dims[2],
        report->cut_dims_count > 0 ? "" : "n/a,",
        report->cut_dims[0], report->cut_dims[1], report->cut_dims[2],
        report->hole_dims_count > 0 ? "" : "n/a,",
        report->hole_dims[0], report->hole_dims[1],
        report->round_dims_count > 0 ? "" : "n/a,",
        report->round_dims[0], report->round_dims[1]);
    fprintf(file, "recipe=%s\n", recipe);
    fprintf(file, "core_checks=sketch:%d/%d dims:%d\n",
        report->sketch_feature_count,
        report->sketch_closed_loop_feature_count,
        report->dimension_observed_count);
    fprintf(file, "learning_confidence=%.3f\n", confidence);
    fprintf(file, "next_iter=%s\n", next_iter);
    fclose(file);
}

static ProError CodexAnalyzeCurrentSolid(
    ProSolid solid,
    const char *part_name,
    CodexSolidGeoReport *report)
{
    ProError status = PRO_TK_NO_ERROR;
    Pro3dPnt outline[2];
    ProSelection place_plane = NULL;
    ProSelection orient_plane = NULL;
    ProSelection largest_surface = NULL;
    ProSelection largest_edge_1 = NULL;
    ProSelection largest_edge_2 = NULL;
    ProSelection proj_surface = NULL;
    ProSelection proj_edge_1 = NULL;
    ProSelection proj_edge_2 = NULL;
    ProSelection global_edge_1 = NULL;
    ProSelection global_edge_2 = NULL;
    ProSelection datum_1 = NULL;
    ProSelection datum_2 = NULL;
    CodexEdgeReferenceContext global_context;
    CodexFeatureMethodContext feature_method_context;
    char line[160];

    if (report == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    memset(report, 0, sizeof(*report));
    memset(&global_context, 0, sizeof(global_context));
    memset(&feature_method_context, 0, sizeof(feature_method_context));
    global_context.solid = solid;

    status = ProSolidOutlineGet(solid, outline);
    report->outline_found = (status == PRO_TK_NO_ERROR) ? 1 : 0;
    CodexDebugStepStatusLine("analyze_solid_outline", status, line, sizeof(line));
    if (status == PRO_TK_NO_ERROR)
    {
        int axis;
        for (axis = 0; axis < 3; ++axis)
        {
            report->outline_min[axis] = outline[0][axis];
            report->outline_max[axis] = outline[1][axis];
            report->overall_size[axis] = outline[1][axis] - outline[0][axis];
        }

        report->target_point[0] = report->outline_min[0] + 8.0;
        report->target_point[1] = report->outline_max[1] - 8.0;
        report->target_point[2] = report->outline_max[2];
        report->target_point_ready = 1;
        snprintf(report->target_point_role, sizeof(report->target_point_role), "top_left_inset_candidate");
        report->target_point_confidence = 0.35;
        snprintf(
            report->target_point_evidence,
            sizeof(report->target_point_evidence),
            "derived_from_solid_outline_with_fixed_inset");
    }
    else
    {
        status = PRO_TK_NO_ERROR;
    }

    status = CodexFindDefaultDatumPlaneSelections(solid, &place_plane, &orient_plane);
    report->default_plane_pair_found = (status == PRO_TK_NO_ERROR) ? 1 : 0;
    CodexDebugStepStatusLine("analyze_default_plane_pair", status, line, sizeof(line));

    status = CodexCountPlanarSurfaces(solid, &report->planar_surface_count);
    CodexDebugStepStatusLine("analyze_planar_surface_count", status, line, sizeof(line));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexFindLargestPlanarSurfaceAndEdges(solid, &largest_surface, &largest_edge_1, &largest_edge_2);
    report->largest_plane_found = (status == PRO_TK_NO_ERROR) ? 1 : 0;
    report->largest_plane_edge_pair_found = report->largest_plane_found;
    CodexDebugStepStatusLine("analyze_largest_plane", status, line, sizeof(line));
    if (status == PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("analyze_back_face_candidate=largest_planar_surface");
        snprintf(report->primary_placement_face_role, sizeof(report->primary_placement_face_role), "largest_planar_face");
        snprintf(
            report->primary_placement_face_evidence,
            sizeof(report->primary_placement_face_evidence),
            "largest planar surface with orthogonal edge pair");
    }

    if (largest_surface != NULL)
    {
        CodexEdgeReferenceContext largest_context;
        ProModelitem surface_item;
        ProSurface surface = NULL;
        memset(&largest_context, 0, sizeof(largest_context));
        largest_context.solid = solid;
        if (ProSelectionModelitemGet(largest_surface, &surface_item) == PRO_TK_NO_ERROR &&
            ProGeomitemToSurface((ProGeomitem *)&surface_item, &surface) == PRO_TK_NO_ERROR &&
            CodexCollectLineEdgeSelectionsOnSurface(solid, surface, &largest_context) == PRO_TK_NO_ERROR)
        {
            int i;
            int j;
            for (i = 0; i < largest_context.count; ++i)
            {
                for (j = i + 1; j < largest_context.count; ++j)
                {
                    double dot = fabs(
                        largest_context.directions[i][0] * largest_context.directions[j][0] +
                        largest_context.directions[i][1] * largest_context.directions[j][1] +
                        largest_context.directions[i][2] * largest_context.directions[j][2]);
                    if (dot < 0.15)
                    {
                        double score = largest_context.lengths[i] * largest_context.lengths[j];
                        if (score > report->largest_plane_score)
                        {
                            report->largest_plane_score = score;
                            report->largest_plane_edge_len_1 = largest_context.lengths[i];
                            report->largest_plane_edge_len_2 = largest_context.lengths[j];
                        }
                    }
                }
            }
        }
        CodexFreeEdgeReferenceContext(&largest_context);
    }

    if (report->largest_plane_found)
    {
        double outline_area = 0.0;
        double edge_area = report->largest_plane_edge_len_1 * report->largest_plane_edge_len_2;
        if (report->outline_found)
        {
            double size_a = report->overall_size[0];
            double size_b = report->overall_size[1];
            double size_c = report->overall_size[2];
            double areas[3];
            areas[0] = size_a * size_b;
            areas[1] = size_a * size_c;
            areas[2] = size_b * size_c;
            outline_area = areas[0];
            if (areas[1] > outline_area) outline_area = areas[1];
            if (areas[2] > outline_area) outline_area = areas[2];
        }
        report->primary_placement_face_score = edge_area;
        if (outline_area > 1e-9)
        {
            report->primary_placement_face_confidence = edge_area / outline_area;
            if (report->primary_placement_face_confidence > 0.98) report->primary_placement_face_confidence = 0.98;
        }
        else
        {
            report->primary_placement_face_confidence = 0.60;
        }
    }

    status = CodexFindProjectionSurfaceAndEdges(solid, &proj_surface, &proj_edge_1, &proj_edge_2);
    report->projection_surface_found = (status == PRO_TK_NO_ERROR) ? 1 : 0;
    CodexDebugStepStatusLine("analyze_projection_surface_pair", status, line, sizeof(line));
    if (report->projection_surface_found)
    {
        snprintf(report->orientation_reference_role, sizeof(report->orientation_reference_role), "surface_edge_pair");
        report->orientation_reference_confidence = 0.85;
        snprintf(report->orientation_reference_evidence, sizeof(report->orientation_reference_evidence), "projection surface with orthogonal edges");
    }

    status = CodexFindProjectionEdgesAcrossSolid(solid, &global_edge_1, &global_edge_2);
    report->projection_global_pair_found = (status == PRO_TK_NO_ERROR) ? 1 : 0;
    CodexDebugStepStatusLine("analyze_projection_global_pair", status, line, sizeof(line));
    if (!report->projection_surface_found && report->projection_global_pair_found)
    {
        snprintf(report->orientation_reference_role, sizeof(report->orientation_reference_role), "global_edge_pair");
        report->orientation_reference_confidence = 0.70;
        snprintf(report->orientation_reference_evidence, sizeof(report->orientation_reference_evidence), "orthogonal edges chosen from whole-solid planar edge pool");
    }

    {
        ProSolidBody *bodies = NULL;
        int body_count = 0;
        int body_index;
        status = ProSolidBodiesCollect(solid, &bodies);
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProArraySizeGet((ProArray)bodies, &body_count);
        }
        if (status == PRO_TK_NO_ERROR)
        {
            for (body_index = 0; body_index < body_count; ++body_index)
            {
                status = ProSolidBodySurfaceVisit(&bodies[body_index], CodexVisitPlaneSurfaceCollectEdges, &global_context);
                if (status == PRO_TK_E_NOT_FOUND)
                {
                    status = PRO_TK_NO_ERROR;
                }
                if (status != PRO_TK_NO_ERROR)
                {
                    break;
                }
            }
        }
        if (bodies != NULL)
        {
            ProArrayFree((ProArray *)&bodies);
        }
    }
    report->projection_global_edge_pool_count = global_context.count;
    snprintf(line, sizeof(line), "analyze_projection_global_edge_pool=%d", report->projection_global_edge_pool_count);
    CodexAppendDebugFile(line);

    status = ProSolidFeatVisit(solid, CodexVisitFeatureMethod, NULL, &feature_method_context);
    if (status == PRO_TK_NO_ERROR || status == PRO_TK_E_NOT_FOUND)
    {
        status = PRO_TK_NO_ERROR;
        report->modeling_feature_count = feature_method_context.modeling_feature_count;
        report->protrusion_feature_count = feature_method_context.protrusion_feature_count;
        report->hole_feature_count = feature_method_context.hole_feature_count;
        report->round_feature_count = feature_method_context.round_feature_count;
        report->chamfer_feature_count = feature_method_context.chamfer_feature_count;
        report->cut_feature_count = feature_method_context.cut_feature_count;
        report->curve_feature_count = feature_method_context.curve_feature_count;
        report->sketch_feature_count = feature_method_context.sketch_feature_count;
        report->sketch_closed_loop_feature_count = feature_method_context.sketch_closed_loop_feature_count;
        report->sketch_setup_plane_feature_count = feature_method_context.sketch_setup_plane_feature_count;
        report->sketch_total_entity_count = feature_method_context.sketch_total_entity_count;
        report->dimension_observed_count = feature_method_context.dimension_observed_count;
        report->base_dims_count = feature_method_context.base_dims_count;
        report->base_dims[0] = feature_method_context.base_dims[0];
        report->base_dims[1] = feature_method_context.base_dims[1];
        report->base_dims[2] = feature_method_context.base_dims[2];
        report->cut_dims_count = feature_method_context.cut_dims_count;
        report->cut_dims[0] = feature_method_context.cut_dims[0];
        report->cut_dims[1] = feature_method_context.cut_dims[1];
        report->cut_dims[2] = feature_method_context.cut_dims[2];
        report->hole_dims_count = feature_method_context.hole_dims_count;
        report->hole_dims[0] = feature_method_context.hole_dims[0];
        report->hole_dims[1] = feature_method_context.hole_dims[1];
        report->round_dims_count = feature_method_context.round_dims_count;
        report->round_dims[0] = feature_method_context.round_dims[0];
        report->round_dims[1] = feature_method_context.round_dims[1];
        snprintf(
            report->inferred_feature_chain,
            sizeof(report->inferred_feature_chain),
            "%s",
            feature_method_context.inferred_feature_chain[0] != '\0' ? feature_method_context.inferred_feature_chain : "(none)");
        snprintf(
            report->feature_parameter_chain,
            sizeof(report->feature_parameter_chain),
            "%s",
            feature_method_context.feature_parameter_chain[0] != '\0' ? feature_method_context.feature_parameter_chain : "(none)");

        if (report->protrusion_feature_count > 0 && report->hole_feature_count > 0)
        {
            snprintf(report->inferred_modeling_method, sizeof(report->inferred_modeling_method), "extrude_first_then_hole_driven");
        }
        else if (report->protrusion_feature_count > 0 && report->round_feature_count > 0)
        {
            snprintf(report->inferred_modeling_method, sizeof(report->inferred_modeling_method), "extrude_first_then_round_refinement");
        }
        else if (report->curve_feature_count > 0 && report->protrusion_feature_count > 0)
        {
            snprintf(report->inferred_modeling_method, sizeof(report->inferred_modeling_method), "sketch_curve_then_protrusion_chain");
        }
        else if (report->protrusion_feature_count > 0)
        {
            snprintf(report->inferred_modeling_method, sizeof(report->inferred_modeling_method), "protrusion_dominant");
        }
        else
        {
            snprintf(report->inferred_modeling_method, sizeof(report->inferred_modeling_method), "unknown_or_nonstandard");
        }

        snprintf(
            line,
            sizeof(line),
            "analyze_feature_method=features:%d; chain:%s",
            report->modeling_feature_count,
            report->inferred_feature_chain);
        CodexAppendDebugFile(line);
    }
    CodexDebugStepStatusLine("analyze_feature_method_visit", status, line, sizeof(line));

    status = CodexFindNamedSurfaceSelection(solid, L"TOP", &datum_1);
    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexFindNamedSurfaceSelection(solid, L"RIGHT", &datum_2);
    }
    report->datum_projection_pair_found = (status == PRO_TK_NO_ERROR) ? 1 : 0;
    CodexDebugStepStatusLine("analyze_datum_projection_pair", status, line, sizeof(line));
    if (report->orientation_reference_role[0] == '\0' && report->datum_projection_pair_found)
    {
        snprintf(report->orientation_reference_role, sizeof(report->orientation_reference_role), "datum_intersection_pair");
        report->orientation_reference_confidence = 0.45;
        snprintf(report->orientation_reference_evidence, sizeof(report->orientation_reference_evidence), "fallback named datum surfaces");
    }

    if (report->target_point_ready && report->primary_placement_face_confidence >= 0.75)
    {
        report->target_point_confidence = 0.75;
        snprintf(report->target_point_evidence, sizeof(report->target_point_evidence), "solid outline + strong largest planar face candidate");
    }

    CodexWriteModelAnalysisReport(part_name, report);
    CodexWriteModelLearningReport(part_name, report);
    CodexWriteModelRebuildSignature(part_name, report);
    CodexWriteRebuildActionsPreview(part_name, report);
    CodexWriteRebuildFeatureGraph(part_name, report);
    CodexAppendDebugFile("analyze_current_solid_report_written=1");
    status = PRO_TK_NO_ERROR;

cleanup:
    if (place_plane != NULL) ProSelectionFree(&place_plane);
    if (orient_plane != NULL) ProSelectionFree(&orient_plane);
    if (largest_surface != NULL) ProSelectionFree(&largest_surface);
    if (largest_edge_1 != NULL) ProSelectionFree(&largest_edge_1);
    if (largest_edge_2 != NULL) ProSelectionFree(&largest_edge_2);
    if (proj_surface != NULL) ProSelectionFree(&proj_surface);
    if (proj_edge_1 != NULL) ProSelectionFree(&proj_edge_1);
    if (proj_edge_2 != NULL) ProSelectionFree(&proj_edge_2);
    if (global_edge_1 != NULL) ProSelectionFree(&global_edge_1);
    if (global_edge_2 != NULL) ProSelectionFree(&global_edge_2);
    if (datum_1 != NULL) ProSelectionFree(&datum_1);
    if (datum_2 != NULL) ProSelectionFree(&datum_2);
    CodexFreeEdgeReferenceContext(&global_context);
    return status;
}

static ProError CodexCreateSketchExtrudeFeature(
    ProSolid solid,
    double primary_size,
    double secondary_size,
    double depth,
    int sketch_only,
    int feature_type,
    CodexSectionBuilderFn section_builder,
    const wchar_t *place_plane_name,
    const wchar_t *orient_plane_name,
    const char *mode_label,
    const char *section_stage_label,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    {
    ProError status = PRO_TK_NO_ERROR;
    ProErrorlist errors;
    ProErrorlist ext_errors;
    ProSelection model_sel = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProSelection place_plane_tree_sel = NULL;
    ProSelection orient_plane_tree_sel = NULL;
    ProSelection circle_proj_refs[2] = {NULL, NULL};
    ProSurface place_plane_surface = NULL;
    ProSurface orient_plane_surface = NULL;
    ProReference sketch_plane_ref = NULL;
    ProReference orient_plane_ref = NULL;
    ProMdl current_model = NULL;
    ProModelitem model_item;
    ProFeature sketch_feature;
    ProFeatureCreateOptions *opts = NULL;
    ProFeatureCreateOptions *redefine_opts = NULL;
    ProElement root = NULL;
    ProElement e_feature_type = NULL;
    ProElement e_curve_type = NULL;
    ProElement e_std_section = NULL;
    ProElement e_std_sec_setup_plane = NULL;
    ProElement e_std_sec_plane = NULL;
    ProElement e_std_sec_plane_view_dir = NULL;
    ProElement e_std_sec_plane_orient_dir = NULL;
    ProElement e_std_sec_plane_orient_ref = NULL;
    ProElement created_elemtree = NULL;
    ProElement sketch_element = NULL;
    ProSection section = NULL;
    ProElempath sketch_path = NULL;
    ProElempathItem path_items_nested[2];
    ProAsmcomppath comp_path;
    char stage_log[1024] = "";
    char ext_debug[256] = "";
    int projected_ref_ids[2] = {-1, -1};

    (void)feature_type;

    memset(&errors, 0, sizeof(errors));
    memset(&ext_errors, 0, sizeof(ext_errors));
    memset(&sketch_feature, 0, sizeof(sketch_feature));
    memset(&comp_path, 0, sizeof(comp_path));
    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }

    CodexAppendDebugFile("mode=external_sketch_extrude_no_internal");
    if (mode_label != NULL)
    {
        char line[192];
        snprintf(line, sizeof(line), "feature_branch=%s; primary=%.3f; secondary=%.3f; depth=%.3f", mode_label, primary_size, secondary_size, depth);
        CodexAppendDebugFile(line);
    }
    if (sketch_only)
    {
        CodexAppendDebugFile("sketch_only_mode=1");
    }

    if (place_plane_name != NULL && place_plane_name[0] != L'\0')
    {
        status = CodexFindNamedDatumPlaneReferenceSelection(solid, place_plane_name, &place_plane_sel, stage_log, sizeof(stage_log));
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "find_named_place_plane", status);
        CodexCheckpointDebug(stage_log);
    }
    else
    {
        status = CodexFindDefaultDatumPlaneSelections(solid, &place_plane_sel, &orient_plane_sel);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "find_default_planes", status);
        CodexCheckpointDebug(stage_log);
        if (status != PRO_TK_NO_ERROR)
        {
            status = CodexFindModelPlaneSurfaceSelections(solid, &place_plane_sel, &orient_plane_sel);
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "fallback_find_model_planes", status);
            CodexCheckpointDebug(stage_log);
        }
    }
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    if (orient_plane_sel == NULL && orient_plane_name != NULL && orient_plane_name[0] != L'\0')
    {
        status = CodexFindNamedDatumPlaneReferenceSelection(solid, orient_plane_name, &orient_plane_sel, stage_log, sizeof(stage_log));
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "find_named_orient_plane", status);
        CodexCheckpointDebug(stage_log);
    }
    else if (orient_plane_sel == NULL)
    {
        status = CodexFindNamedSurfaceSelection(solid, L"TOP", &orient_plane_sel);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "fallback_find_named_top_orient", status);
        CodexCheckpointDebug(stage_log);
    }
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = CodexSelectionToSurface(place_plane_sel, solid, &place_plane_surface);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_sec_plane_surface", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = CodexSelectionToSurface(orient_plane_sel, solid, &orient_plane_surface);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_orient_plane_surface", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = CodexCopySurfaceSelectionOfficial(solid, place_plane_surface, &place_plane_tree_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "copy_sec_plane_sel_official", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = CodexCopySurfaceSelectionOfficial(solid, orient_plane_surface, &orient_plane_tree_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "copy_orient_plane_sel_official", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "alloc_root", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CURVE, &e_feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_feature_type_curve", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = CodexElementInt(PRO_E_CURVE_TYPE, PRO_CURVE_TYPE_SKETCHED, &e_curve_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_curve_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_curve_type_sketched", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = ProElementAlloc(PRO_E_STD_SECTION, &e_std_section);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "add_std_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &e_std_sec_setup_plane);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_section, NULL, e_std_sec_setup_plane);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "add_std_sec_setup_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = ProSelectionToReference(place_plane_tree_sel, &sketch_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_PLANE, &e_std_sec_plane);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(e_std_sec_plane, sketch_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, PRO_SEC_VIEW_DIR_SIDE_ONE, &e_std_sec_plane_view_dir);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_view_dir);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_view_dir", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, CodexPlaceholderOrientDirChoose(place_plane_sel, orient_plane_sel), &e_std_sec_plane_orient_dir);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_orient_dir);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_orient_dir", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = ProSelectionToReference(orient_plane_tree_sel, &orient_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_PLANE_ORIENT_REF, &e_std_sec_plane_orient_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(e_std_sec_plane_orient_ref, orient_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_orient_ref);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_orient_ref", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = ProMdlCurrentGet(&current_model);
    if (status == PRO_TK_NO_ERROR) status = ProMdlToModelitem(current_model, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &sketch_feature, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "create_incomplete_sketch_feature", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = ProFeatureElemtreeExtract(&sketch_feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree);
    if (status == PRO_TK_NO_ERROR) status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR)
    {
        path_items_nested[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[0].path_item.elem_id = PRO_E_STD_SECTION;
        path_items_nested[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[1].path_item.elem_id = PRO_E_SKETCHER;
        status = ProElempathDataSet(sketch_path, path_items_nested, 2);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_sketch_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    if (section_builder == CodexBuildCircleSection)
    {
        status = CodexFindNamedSurfaceSelection(solid, L"TOP", &circle_proj_refs[0]);
        if (status == PRO_TK_NO_ERROR)
        {
            status = CodexFindNamedSurfaceSelection(solid, L"RIGHT", &circle_proj_refs[1]);
        }
        if (status != PRO_TK_NO_ERROR)
        {
            if (circle_proj_refs[0] != NULL) ProSelectionFree(&circle_proj_refs[0]);
            if (circle_proj_refs[1] != NULL) ProSelectionFree(&circle_proj_refs[1]);
            circle_proj_refs[0] = NULL;
            circle_proj_refs[1] = NULL;
            status = ProSelectionCopy(orient_plane_sel, &circle_proj_refs[0]);
            if (status == PRO_TK_NO_ERROR)
            {
                status = CodexFindNamedSurfaceSelection(solid, L"RIGHT", &circle_proj_refs[1]);
            }
        }
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "prepare_circle_proj_refs", status);
        CodexCheckpointDebug(stage_log);
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProSectionEntityFromProjection(section, circle_proj_refs[0], &projected_ref_ids[0]);
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "project_circle_ref0", status);
            CodexCheckpointDebug(stage_log);
        }
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProSectionEntityFromProjection(section, circle_proj_refs[1], &projected_ref_ids[1]);
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "project_circle_ref1", status);
            CodexCheckpointDebug(stage_log);
        }
        if (status != PRO_TK_NO_ERROR) goto cleanup_new;
    }
    else if (section_builder == CodexBuildRectangleSection || section_builder == CodexBuildHexagonSection || section_builder == CodexBuildLSection || section_builder == CodexBuildProfileJsonSection)
    {
        ProSelection rect_proj_refs[2] = {NULL, NULL};
        const wchar_t *fallback_ref_name = CodexChooseProjectedFallbackPlane(place_plane_name, orient_plane_name);

        status = CodexFindNamedProjectionPlaneSelection(solid, orient_plane_name, &rect_proj_refs[0]);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "prepare_rectangle_proj_ref0", status);
        CodexCheckpointDebug(stage_log);
        if (status == PRO_TK_NO_ERROR)
        {
            status = CodexFindNamedSurfaceSelection(solid, fallback_ref_name, &rect_proj_refs[1]);
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "prepare_rectangle_proj_ref1", status);
            CodexCheckpointDebug(stage_log);
        }
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProSectionEntityFromProjection(section, rect_proj_refs[0], &projected_ref_ids[0]);
            CodexAppendStageStatus(
                stage_log,
                sizeof(stage_log),
                (section_builder == CodexBuildHexagonSection || section_builder == CodexBuildLSection || section_builder == CodexBuildProfileJsonSection) ? "project_polygon_ref0" : "project_rectangle_ref0",
                status);
            CodexCheckpointDebug(stage_log);
        }
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProSectionEntityFromProjection(section, rect_proj_refs[1], &projected_ref_ids[1]);
            CodexAppendStageStatus(
                stage_log,
                sizeof(stage_log),
                (section_builder == CodexBuildHexagonSection || section_builder == CodexBuildLSection || section_builder == CodexBuildProfileJsonSection) ? "project_polygon_ref1" : "project_rectangle_ref1",
                status);
            CodexCheckpointDebug(stage_log);
        }
        if (rect_proj_refs[0] != NULL) ProSelectionFree(&rect_proj_refs[0]);
        if (rect_proj_refs[1] != NULL) ProSelectionFree(&rect_proj_refs[1]);
        if (status != PRO_TK_NO_ERROR) goto cleanup_new;
    }

    status = CodexPopulateSectionForBuilder(section, section_builder, primary_size, secondary_size);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), section_stage_label, status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = ProElementSpecialvalueSet(sketch_element, (ProAppData)section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_sketch_section_back", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
    if (status == PRO_TK_NO_ERROR)
    {
        redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
        status = ProFeatureWithoptionsRedefine(&comp_path, &sketch_feature, created_elemtree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "redefine_sketch_feature", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup_new;

    if (!sketch_only)
    {
        status = CodexCreateExternalSketchProtrusion(solid, &sketch_feature, depth, &ext_errors, ext_debug, sizeof(ext_debug));
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "create_external_sketch_protrusion", status);
        if (ext_debug[0] != '\0')
        {
            CodexAppendText(stage_log, sizeof(stage_log), ext_debug);
        }
        CodexCheckpointDebug(stage_log);
    }
    else
    {
        status = PRO_TK_NO_ERROR;
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "skip_external_sketch_protrusion", status);
        CodexCheckpointDebug(stage_log);
    }

cleanup_new:
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", stage_log[0] != '\0' ? stage_log : "; no debug generated");
    }
    if (redefine_opts != NULL) ProArrayFree((ProArray *)&redefine_opts);
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (sketch_path != NULL) ProElempathFree(&sketch_path);
    if (created_elemtree != NULL) ProFeatureElemtreeFree(&sketch_feature, created_elemtree);
    if (root != NULL) ProElementFree(&root);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    if (place_plane_tree_sel != NULL) ProSelectionFree(&place_plane_tree_sel);
    if (orient_plane_tree_sel != NULL) ProSelectionFree(&orient_plane_tree_sel);
    if (circle_proj_refs[0] != NULL) ProSelectionFree(&circle_proj_refs[0]);
    if (circle_proj_refs[1] != NULL) ProSelectionFree(&circle_proj_refs[1]);
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    return status;
    }
    ProError status;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProModelitem model_item;
    ProFeature feature;
    ProFeatureCreateOptions *opts = NULL;
    ProElement root = NULL;
    ProElement e_feature_type = NULL;
    ProElement e_feature_form = NULL;
    ProElement e_ext_surf_cut_solid_type = NULL;
    ProElement e_remove_material = NULL;
    ProElement e_std_ext_depth = NULL;
    ProElement e_ext_depth_from = NULL;
    ProElement e_ext_depth_from_type = NULL;
    ProElement e_ext_depth_from_value = NULL;
    ProElement e_ext_depth_to = NULL;
    ProElement e_ext_depth_to_type = NULL;
    ProElement e_ext_depth_to_value = NULL;
    ProElement e_std_section = NULL;
    ProElement e_std_sec_setup_plane = NULL;
    ProElement e_std_sec_plane = NULL;
    ProElement e_std_sec_plane_view_dir = NULL;
    ProElement e_std_sec_plane_orient_dir = NULL;
    ProElement e_std_sec_plane_orient_ref = NULL;
    ProElement created_elemtree = NULL;
    ProElement sketch_element = NULL;
    ProElempath sketch_path = NULL;
    ProElempathItem path_items_direct[1];
    ProElempathItem path_items_nested[2];
    ProSection section = NULL;
    ProSection precheck_section = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProAsmcomppath comp_path;
    ProFeatureCreateOptions *redefine_opts = NULL;
    char stage_log[1024] = "";
    char mode_line[160];
    char precheck_fragment[160];
    double depth_value = 120.0;
    ProSectionShape precheck_shape = PRO_SECSHAPE_EMPTY;
    ProIntlist precheck_entity_ids = NULL;
    int precheck_entity_count = 0;
    int is_bracket_rib_mode = 0;
    int rib_safety_short_circuit = 0;

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&comp_path, 0, sizeof(comp_path));
    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }

    if (depth > 0.0)
    {
        depth_value = depth;
    }

    snprintf(mode_line, sizeof(mode_line), "mode=official_sample_ugsktfirstfeaturecreate_%s", mode_label);
    CodexAppendDebugFile(mode_line);
    snprintf(mode_line, sizeof(mode_line), "feature_branch=%s; primary=%.3f; secondary=%.3f; depth=%.3f", mode_label, primary_size, secondary_size, depth_value);
    CodexAppendDebugFile(mode_line);
    is_bracket_rib_mode = (feature_type != PRO_FEAT_FIRST_FEAT && strcmp(mode_label, "bracket_rib") == 0);

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "alloc_root", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TYPE, &e_feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_feature_type, feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_feature_type", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_FORM, &e_feature_form);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_feature_form, PRO_EXTRUDE);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_form);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_feature_form", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_EXT_DEPTH, &e_std_ext_depth);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_ext_depth);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "add_std_ext_depth", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    if (feature_type != PRO_FEAT_FIRST_FEAT)
    {
        status = ProElementAlloc(PRO_E_STD_SECTION, &e_std_section);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_section);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "add_std_section", status);
        CodexCheckpointDebug(stage_log);
        if (status != PRO_TK_NO_ERROR) goto cleanup;

        status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &e_std_sec_setup_plane);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_section, NULL, e_std_sec_setup_plane);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "add_std_sec_setup_plane", status);
        CodexCheckpointDebug(stage_log);
        if (status != PRO_TK_NO_ERROR) goto cleanup;

        if (is_bracket_rib_mode)
        {
            status = CodexFindModelPlaneSurfaceSelections(solid, &place_plane_sel, &orient_plane_sel);
        }
        else
        {
            status = CodexFindDefaultDatumPlaneSelections(solid, &place_plane_sel, &orient_plane_sel);
        }
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "find_default_planes", status);
        CodexCheckpointDebug(stage_log);
        if (status != PRO_TK_NO_ERROR)
        {
            if (is_bracket_rib_mode)
            {
                rib_safety_short_circuit = 1;
                CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_create_skipped_for_safety", status);
                CodexCheckpointDebug(stage_log);
            }
            goto cleanup;
        }

        status = CodexElementSelection(PRO_E_STD_SEC_PLANE, place_plane_sel, &e_std_sec_plane);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_plane", status);
        CodexCheckpointDebug(stage_log);
        if (status != PRO_TK_NO_ERROR) goto cleanup;

        status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, PRO_SEC_VIEW_DIR_SIDE_ONE, &e_std_sec_plane_view_dir);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_view_dir);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_view_dir", status);
        CodexCheckpointDebug(stage_log);
        if (status != PRO_TK_NO_ERROR) goto cleanup;

        status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, PRO_SEC_ORIENT_DIR_UP, &e_std_sec_plane_orient_dir);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_orient_dir);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_orient_dir", status);
        CodexCheckpointDebug(stage_log);
        if (status != PRO_TK_NO_ERROR) goto cleanup;

        status = CodexElementSelection(PRO_E_STD_SEC_PLANE_ORIENT_REF, orient_plane_sel, &e_std_sec_plane_orient_ref);
        if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_orient_ref);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_orient_ref", status);
        CodexCheckpointDebug(stage_log);
        if (status != PRO_TK_NO_ERROR) goto cleanup;
    }

    if (is_bracket_rib_mode)
    {
        status = (place_plane_sel != NULL && orient_plane_sel != NULL) ? PRO_TK_NO_ERROR : PRO_TK_GENERAL_ERROR;
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "precheck_rib_inputs", status);
        CodexCheckpointDebug(stage_log);
        if (status != PRO_TK_NO_ERROR)
        {
            rib_safety_short_circuit = 1;
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_create_skipped_for_safety", status);
            CodexCheckpointDebug(stage_log);
            goto cleanup;
        }

        status = section_builder(&precheck_section, primary_size, secondary_size);
        if (status == PRO_TK_NO_ERROR) status = ProSectionShapeGet(precheck_section, &precheck_shape);
        if (status == PRO_TK_NO_ERROR) status = ProSectionEntityIdsGet(precheck_section, &precheck_entity_ids, &precheck_entity_count);
        if (status == PRO_TK_NO_ERROR && precheck_shape == PRO_SECSHAPE_EMPTY) status = PRO_TK_GENERAL_ERROR;
        if (status == PRO_TK_NO_ERROR && precheck_entity_count <= 0) status = PRO_TK_GENERAL_ERROR;
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "precheck_rib_section", status);
        if (status == PRO_TK_NO_ERROR)
        {
            snprintf(
                precheck_fragment,
                sizeof(precheck_fragment),
                "; rib_precheck_shape=%d; rib_precheck_entities=%d",
                (int)precheck_shape,
                precheck_entity_count);
            CodexAppendText(stage_log, sizeof(stage_log), precheck_fragment);
        }
        CodexCheckpointDebug(stage_log);
        if (status != PRO_TK_NO_ERROR)
        {
            rib_safety_short_circuit = 1;
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_create_skipped_for_safety", status);
            CodexCheckpointDebug(stage_log);
            goto cleanup;
        }
    }

    status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM, &e_ext_depth_from);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_ext_depth, NULL, e_ext_depth_from);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM_TYPE, &e_ext_depth_from_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_ext_depth_from_type, PRO_EXT_DEPTH_FROM_BLIND);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_from, NULL, e_ext_depth_from_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM_VALUE, &e_ext_depth_from_value);
    if (status == PRO_TK_NO_ERROR) status = ProElementDoubleSet(e_ext_depth_from_value, depth_value);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_from, NULL, e_ext_depth_from_value);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_depth_from", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_EXT_DEPTH_TO, &e_ext_depth_to);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_ext_depth, NULL, e_ext_depth_to);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_TO_TYPE, &e_ext_depth_to_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_ext_depth_to_type, PRO_EXT_DEPTH_TO_BLIND);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_to, NULL, e_ext_depth_to_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_TO_VALUE, &e_ext_depth_to_value);
    if (status == PRO_TK_NO_ERROR) status = ProElementDoubleSet(e_ext_depth_to_value, 0.0);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_to, NULL, e_ext_depth_to_value);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_depth_to", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "create_model_sel", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    if (is_bracket_rib_mode)
    {
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_create_attempt", PRO_TK_NO_ERROR);
        CodexCheckpointDebug(stage_log);
    }

    status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "create_incomplete_feature", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    ProArrayFree((ProArray *)&opts);
    opts = NULL;

    status = ProFeatureElemtreeExtract(&feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "extract_feature_tree", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    path_items_direct[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
    path_items_direct[0].path_item.elem_id = PRO_E_SKETCHER;
    path_items_nested[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
    path_items_nested[0].path_item.elem_id = PRO_E_STD_SECTION;
    path_items_nested[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
    path_items_nested[1].path_item.elem_id = PRO_E_SKETCHER;

    status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR) status = ProElempathDataSet(sketch_path, path_items_direct, 1);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
    if (status != PRO_TK_NO_ERROR)
    {
        ProError nested_status = ProElempathDataSet(sketch_path, path_items_nested, 2);
        if (nested_status == PRO_TK_NO_ERROR)
        {
            nested_status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
        }
        status = nested_status;
    }
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_sketch_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = section_builder(&section, primary_size, secondary_size);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueSet(sketch_element, (ProAppData)section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), section_stage_label, status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
        status = ProFeatureWithoptionsRedefine(&comp_path, &feature, created_elemtree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "redefine_feature", status);
    CodexCheckpointDebug(stage_log);

cleanup:
    if (is_bracket_rib_mode && rib_safety_short_circuit)
    {
        CodexAppendDebugFile("stage=rib_safety_return_begin");
        CodexAppendDebugFile("stage=rib_safety_return_end");
    }
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", stage_log[0] != '\0' ? stage_log : "; no debug generated");
    }
    CodexAppendDebugFile("stage=cleanup_official_sample_path");

    if (redefine_opts != NULL) ProArrayFree((ProArray *)&redefine_opts);
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (precheck_entity_ids != NULL) ProArrayFree((ProArray *)&precheck_entity_ids);
    if (precheck_section != NULL) ProSectionFree(&precheck_section);
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    if (sketch_path != NULL) ProElempathFree(&sketch_path);
    if (created_elemtree != NULL) ProFeatureElemtreeFree(&feature, created_elemtree);
    if (root != NULL) ProElementFree(&root);
    if (model_sel != NULL) ProSelectionFree(&model_sel);

    return status;
}

static ProError CodexCreateRectangleSketchCurve(
    ProSolid solid,
    double length,
    double width,
    double height,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    return CodexCreateSketchExtrudeFeature(
        solid,
        length,
        width,
        height,
        0,
        PRO_FEAT_FIRST_FEAT,
        CodexBuildRectangleSection,
        NULL,
        NULL,
        "rectangle",
        "build_rectangle_section",
        out_errors,
        debug_log,
        debug_log_size);
}

static ProError CodexCreateRectangleSketchCurveOnNamedPlanes(
    ProSolid solid,
    double length,
    double width,
    double height,
    const wchar_t *place_plane_name,
    const wchar_t *orient_plane_name,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    return CodexCreateSketchExtrudeFeature(
        solid,
        length,
        width,
        height,
        0,
        PRO_FEAT_FIRST_FEAT,
        CodexBuildRectangleSection,
        place_plane_name,
        orient_plane_name,
        "rectangle_on_named_planes",
        "build_rectangle_section",
        out_errors,
        debug_log,
        debug_log_size);
}

static const wchar_t *CodexChooseProjectedFallbackPlane(
    const wchar_t *place_plane_name,
    const wchar_t *orient_plane_name)
{
    static const wchar_t *candidates[] = {L"TOP", L"RIGHT", L"FRONT"};
    int i;

    for (i = 0; i < (int)(sizeof(candidates) / sizeof(candidates[0])); ++i)
    {
        const wchar_t *candidate = candidates[i];
        if (place_plane_name != NULL && _wcsicmp(candidate, place_plane_name) == 0)
        {
            continue;
        }
        if (orient_plane_name != NULL && _wcsicmp(candidate, orient_plane_name) == 0)
        {
            continue;
        }
        return candidate;
    }

    return L"FRONT";
}

static ProError CodexProjectSecondaryReferencePlane(
    ProSolid solid,
    ProSection section,
    const wchar_t *place_plane_name,
    const wchar_t *orient_plane_name,
    int *projected_ref_id)
{
    static const wchar_t *candidates[] = {L"TOP", L"RIGHT", L"FRONT"};
    int i;

    if (solid == NULL || section == NULL || projected_ref_id == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    for (i = 0; i < (int)(sizeof(candidates) / sizeof(candidates[0])); ++i)
    {
        const wchar_t *candidate = candidates[i];
        ProSelection candidate_sel = NULL;
        ProError status;
        char unused_log[64] = "";

        if (place_plane_name != NULL && _wcsicmp(candidate, place_plane_name) == 0)
        {
            continue;
        }
        if (orient_plane_name != NULL && _wcsicmp(candidate, orient_plane_name) == 0)
        {
            continue;
        }

        status = CodexFindNamedProjectionPlaneSelection(solid, candidate, &candidate_sel);
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProSectionEntityFromProjection(section, candidate_sel, projected_ref_id);
            ProSelectionFree(&candidate_sel);
            candidate_sel = NULL;
            if (status == PRO_TK_NO_ERROR)
            {
                return status;
            }
        }

        status = CodexFindNamedDatumPlaneReferenceSelection(
            solid,
            candidate,
            &candidate_sel,
            unused_log,
            sizeof(unused_log));
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProSectionEntityFromProjection(section, candidate_sel, projected_ref_id);
            ProSelectionFree(&candidate_sel);
            candidate_sel = NULL;
            if (status == PRO_TK_NO_ERROR)
            {
                return status;
            }
        }

        status = CodexFindNamedSurfaceSelection(solid, candidate, &candidate_sel);
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProSectionEntityFromProjection(section, candidate_sel, projected_ref_id);
            ProSelectionFree(&candidate_sel);
            candidate_sel = NULL;
            if (status == PRO_TK_NO_ERROR)
            {
                return status;
            }
        }
    }

    return PRO_TK_BAD_INPUTS;
}

static ProError CodexCreateRectangleSketchOnlyOnNamedPlanes(
    ProSolid solid,
    double length,
    double width,
    const wchar_t *place_plane_name,
    const wchar_t *orient_plane_name,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    return CodexCreateSketchExtrudeFeature(
        solid,
        length,
        width,
        0.0,
        1,
        PRO_FEAT_FIRST_FEAT,
        CodexBuildRectangleSection,
        place_plane_name,
        orient_plane_name,
        "rectangle_sketch_only_on_named_planes",
        "build_rectangle_section",
        out_errors,
        debug_log,
        debug_log_size);
}

static ProError CodexCreateRectangleSketchOnlyFeatureOnNamedPlanes(
    ProSolid solid,
    double length,
    double width,
    const wchar_t *place_plane_name,
    const wchar_t *projection_place_plane_name,
    const wchar_t *orient_plane_name,
    int use_projection_refs,
    ProFeature *out_sketch_feature,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status = PRO_TK_NO_ERROR;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProSelection place_plane_tree_sel = NULL;
    ProSelection orient_plane_tree_sel = NULL;
    ProSurface place_plane_surface = NULL;
    ProSurface orient_plane_surface = NULL;
    ProReference sketch_plane_ref = NULL;
    ProReference orient_plane_ref = NULL;
    ProMdl current_model = NULL;
    ProModelitem model_item;
    ProFeature sketch_feature;
    ProFeatureCreateOptions *opts = NULL;
    ProFeatureCreateOptions *redefine_opts = NULL;
    ProElement root = NULL;
    ProElement e_feature_type = NULL;
    ProElement e_curve_type = NULL;
    ProElement e_std_section = NULL;
    ProElement e_std_sec_setup_plane = NULL;
    ProElement e_std_sec_plane = NULL;
    ProElement e_std_sec_plane_view_dir = NULL;
    ProElement e_std_sec_plane_orient_dir = NULL;
    ProElement e_std_sec_plane_orient_ref = NULL;
    ProElement created_elemtree = NULL;
    ProElement sketch_element = NULL;
    ProSection section = NULL;
    ProElempath sketch_path = NULL;
    ProElempathItem path_items_nested[2];
    ProAsmcomppath comp_path;
    char stage_log[1024] = "";
    int projected_ref_ids[2] = {-1, -1};
    ProSelection rect_proj_refs[2] = {NULL, NULL};

    memset(&errors, 0, sizeof(errors));
    memset(&sketch_feature, 0, sizeof(sketch_feature));
    memset(&comp_path, 0, sizeof(comp_path));
    if (out_errors != NULL) memset(out_errors, 0, sizeof(*out_errors));
    if (out_sketch_feature != NULL) memset(out_sketch_feature, 0, sizeof(*out_sketch_feature));

    CodexAppendDebugFile(use_projection_refs ? "mode=external_sketch_fixed_module_with_projection" : "mode=external_sketch_fixed_module_direct_geometry");
    CodexAppendDebugFile(use_projection_refs ? "feature_branch=rectangle_sketch_only_on_named_planes_with_projection" : "feature_branch=rectangle_sketch_only_on_named_planes_direct_geometry");

    status = CodexFindNamedDatumPlaneReferenceSelection(solid, place_plane_name, &place_plane_sel, stage_log, sizeof(stage_log));
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "find_named_place_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFindNamedDatumPlaneReferenceSelection(solid, orient_plane_name, &orient_plane_sel, stage_log, sizeof(stage_log));
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "find_named_orient_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexSelectionToSurface(place_plane_sel, solid, &place_plane_surface);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_sec_plane_surface", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexSelectionToSurface(orient_plane_sel, solid, &orient_plane_surface);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_orient_plane_surface", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexCopySurfaceSelectionOfficial(solid, place_plane_surface, &place_plane_tree_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "copy_sec_plane_sel_official", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexCopySurfaceSelectionOfficial(solid, orient_plane_surface, &orient_plane_tree_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "copy_orient_plane_sel_official", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "alloc_root", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CURVE, &e_feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_feature_type_curve", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_CURVE_TYPE, PRO_CURVE_TYPE_SKETCHED, &e_curve_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_curve_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_curve_type_sketched", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_SECTION, &e_std_section);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "add_std_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &e_std_sec_setup_plane);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_section, NULL, e_std_sec_setup_plane);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "add_std_sec_setup_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(place_plane_tree_sel, &sketch_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_PLANE, &e_std_sec_plane);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(e_std_sec_plane, sketch_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, PRO_SEC_VIEW_DIR_SIDE_ONE, &e_std_sec_plane_view_dir);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_view_dir);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_view_dir", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, CodexPlaceholderOrientDirChoose(place_plane_sel, orient_plane_sel), &e_std_sec_plane_orient_dir);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_orient_dir);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_orient_dir", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(orient_plane_tree_sel, &orient_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_PLANE_ORIENT_REF, &e_std_sec_plane_orient_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(e_std_sec_plane_orient_ref, orient_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_orient_ref);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_orient_ref", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlCurrentGet(&current_model);
    if (status == PRO_TK_NO_ERROR) status = ProMdlToModelitem(current_model, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &sketch_feature, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "create_incomplete_sketch_feature", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureElemtreeExtract(&sketch_feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree);
    if (status == PRO_TK_NO_ERROR) status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR)
    {
        path_items_nested[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[0].path_item.elem_id = PRO_E_STD_SECTION;
        path_items_nested[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[1].path_item.elem_id = PRO_E_SKETCHER;
        status = ProElempathDataSet(sketch_path, path_items_nested, 2);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_sketch_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    if (use_projection_refs)
    {
        status = ProSelectionCopy(orient_plane_sel, &rect_proj_refs[0]);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "prepare_rectangle_proj_ref0", status);
        CodexCheckpointDebug(stage_log);
        if (status == PRO_TK_NO_ERROR)
        {
            status = ProSectionEntityFromProjection(section, rect_proj_refs[0], &projected_ref_ids[0]);
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "project_rectangle_ref0", status);
            CodexCheckpointDebug(stage_log);
        }
        if (status == PRO_TK_NO_ERROR)
        {
            status = CodexProjectSecondaryReferencePlane(
                solid,
                section,
                projection_place_plane_name != NULL ? projection_place_plane_name : place_plane_name,
                orient_plane_name,
                &projected_ref_ids[1]);
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "prepare_rectangle_proj_ref1", status);
            CodexCheckpointDebug(stage_log);
        }
        if (status == PRO_TK_NO_ERROR)
        {
            CodexAppendStageStatus(stage_log, sizeof(stage_log), "project_rectangle_ref1", status);
            CodexCheckpointDebug(stage_log);
        }
        if (status != PRO_TK_NO_ERROR) goto cleanup;
    }
    else
    {
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "skip_projection_refs_direct_geometry", PRO_TK_NO_ERROR);
        CodexCheckpointDebug(stage_log);
    }

    status = CodexPopulateSectionForBuilder(section, CodexBuildRectangleSection, length, width);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "build_rectangle_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementSpecialvalueSet(sketch_element, (ProAppData)section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_sketch_section_back", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
    if (status == PRO_TK_NO_ERROR)
    {
        redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
        status = ProFeatureWithoptionsRedefine(&comp_path, &sketch_feature, created_elemtree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "redefine_sketch_feature", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    if (out_sketch_feature != NULL)
    {
        *out_sketch_feature = sketch_feature;
    }

cleanup:
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", stage_log[0] != '\0' ? stage_log : "; no debug generated");
    }
    if (redefine_opts != NULL) ProArrayFree((ProArray *)&redefine_opts);
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (sketch_path != NULL) ProElempathFree(&sketch_path);
    if (created_elemtree != NULL) ProFeatureElemtreeFree(&sketch_feature, created_elemtree);
    if (root != NULL) ProElementFree(&root);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    if (place_plane_tree_sel != NULL) ProSelectionFree(&place_plane_tree_sel);
    if (orient_plane_tree_sel != NULL) ProSelectionFree(&orient_plane_tree_sel);
    if (rect_proj_refs[0] != NULL) ProSelectionFree(&rect_proj_refs[0]);
    if (rect_proj_refs[1] != NULL) ProSelectionFree(&rect_proj_refs[1]);
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    return status;
}

static ProError CodexCreateRectangleSketchCutOnNamedPlanes(
    ProSolid solid,
    double length,
    double width,
    double height,
    const wchar_t *place_plane_name,
    const wchar_t *projection_place_plane_name,
    const wchar_t *orient_plane_name,
    int std_direction_value,
    int material_side_value,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProErrorlist sketch_errors;
    ProFeature sketch_feature;
    char sketch_log[768] = "";
    char cut_log[768] = "";

    memset(&sketch_errors, 0, sizeof(sketch_errors));
    memset(&sketch_feature, 0, sizeof(sketch_feature));
    if (out_errors != NULL) memset(out_errors, 0, sizeof(*out_errors));

    status = CodexCreateRectangleSketchOnlyFeatureOnNamedPlanes(
        solid,
        length,
        width,
        place_plane_name,
        projection_place_plane_name,
        orient_plane_name,
        1,
        &sketch_feature,
        &sketch_errors,
        sketch_log,
        sizeof(sketch_log));
    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexCreateExternalSketchCut(
            solid,
            &sketch_feature,
            height,
            std_direction_value,
            material_side_value,
            out_errors,
            cut_log,
            sizeof(cut_log));
    }
    else if (out_errors != NULL && sketch_errors.error_number > 0)
    {
        out_errors->error_number = sketch_errors.error_number;
        out_errors->error_list = NULL;
    }

    if (debug_log != NULL && debug_log_size > 0)
    {
        if (status == PRO_TK_NO_ERROR)
        {
            if (sketch_log[0] != '\0' && cut_log[0] != '\0')
            {
                snprintf(debug_log, debug_log_size, "%s; sketch_pipeline=%s", cut_log, sketch_log);
            }
            else
            {
                snprintf(debug_log, debug_log_size, "%s", cut_log[0] != '\0' ? cut_log : sketch_log);
            }
        }
        else
        {
            if (sketch_log[0] != '\0' && cut_log[0] != '\0')
            {
                snprintf(debug_log, debug_log_size, "%s; cut_pipeline=%s", sketch_log, cut_log);
            }
            else
            {
                snprintf(debug_log, debug_log_size, "%s", sketch_log[0] != '\0' ? sketch_log : cut_log);
            }
        }
    }
    return status;
}

static ProError CodexCreateRectangleSketchProtrusionOnNamedPlanes(
    ProSolid solid,
    double length,
    double width,
    double height,
    const wchar_t *place_plane_name,
    const wchar_t *projection_place_plane_name,
    const wchar_t *orient_plane_name,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProErrorlist sketch_errors;
    ProFeature sketch_feature;
    char sketch_log[768] = "";
    char protrusion_log[768] = "";

    memset(&sketch_errors, 0, sizeof(sketch_errors));
    memset(&sketch_feature, 0, sizeof(sketch_feature));
    if (out_errors != NULL) memset(out_errors, 0, sizeof(*out_errors));

    status = CodexCreateRectangleSketchOnlyFeatureOnNamedPlanes(
        solid,
        length,
        width,
        place_plane_name,
        projection_place_plane_name,
        orient_plane_name,
        1,
        &sketch_feature,
        &sketch_errors,
        sketch_log,
        sizeof(sketch_log));
    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexCreateExternalSketchProtrusion(
            solid,
            &sketch_feature,
            height,
            out_errors,
            protrusion_log,
            sizeof(protrusion_log));
    }
    else if (out_errors != NULL && sketch_errors.error_number > 0)
    {
        out_errors->error_number = sketch_errors.error_number;
        out_errors->error_list = NULL;
    }

    if (debug_log != NULL && debug_log_size > 0)
    {
        if (status == PRO_TK_NO_ERROR)
        {
            if (sketch_log[0] != '\0' && protrusion_log[0] != '\0')
            {
                snprintf(debug_log, debug_log_size, "%s; sketch_pipeline=%s", protrusion_log, sketch_log);
            }
            else
            {
                snprintf(debug_log, debug_log_size, "%s", protrusion_log[0] != '\0' ? protrusion_log : sketch_log);
            }
        }
        else
        {
            if (sketch_log[0] != '\0' && protrusion_log[0] != '\0')
            {
                snprintf(debug_log, debug_log_size, "%s; protrusion_pipeline=%s", sketch_log, protrusion_log);
            }
            else
            {
                snprintf(debug_log, debug_log_size, "%s", sketch_log[0] != '\0' ? sketch_log : protrusion_log);
            }
        }
    }
    return status;
}

static ProError CodexCreateProfileJsonSketchCurveOnNamedPlanes(
    ProSolid solid,
    double height,
    const wchar_t *place_plane_name,
    const wchar_t *orient_plane_name,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    return CodexCreateSketchExtrudeFeature(
        solid,
        0.0,
        0.0,
        height,
        0,
        PRO_FEAT_FIRST_FEAT,
        CodexBuildProfileJsonSection,
        place_plane_name,
        orient_plane_name,
        "profile_json_on_named_planes",
        "build_profile_json_section",
        out_errors,
        debug_log,
        debug_log_size);
}

static ProError CodexCreateProfileJsonSketchOnlyFeatureOnNamedPlanes(
    ProSolid solid,
    const wchar_t *place_plane_name,
    const wchar_t *projection_place_plane_name,
    const wchar_t *orient_plane_name,
    ProFeature *out_sketch_feature,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status = PRO_TK_NO_ERROR;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProSelection place_plane_tree_sel = NULL;
    ProSelection orient_plane_tree_sel = NULL;
    ProSurface place_plane_surface = NULL;
    ProSurface orient_plane_surface = NULL;
    ProReference sketch_plane_ref = NULL;
    ProReference orient_plane_ref = NULL;
    ProMdl current_model = NULL;
    ProModelitem model_item;
    ProFeature sketch_feature;
    ProFeatureCreateOptions *opts = NULL;
    ProFeatureCreateOptions *redefine_opts = NULL;
    ProElement root = NULL;
    ProElement e_feature_type = NULL;
    ProElement e_curve_type = NULL;
    ProElement e_std_section = NULL;
    ProElement e_std_sec_setup_plane = NULL;
    ProElement e_std_sec_plane = NULL;
    ProElement e_std_sec_plane_view_dir = NULL;
    ProElement e_std_sec_plane_orient_dir = NULL;
    ProElement e_std_sec_plane_orient_ref = NULL;
    ProElement created_elemtree = NULL;
    ProElement sketch_element = NULL;
    ProSection section = NULL;
    ProElempath sketch_path = NULL;
    ProElempathItem path_items_nested[2];
    ProAsmcomppath comp_path;
    char stage_log[1024] = "";
    int projected_ref_ids[2] = {-1, -1};
    ProSelection proj_refs[1] = {NULL};

    memset(&errors, 0, sizeof(errors));
    memset(&sketch_feature, 0, sizeof(sketch_feature));
    memset(&comp_path, 0, sizeof(comp_path));
    if (out_errors != NULL) memset(out_errors, 0, sizeof(*out_errors));
    if (out_sketch_feature != NULL) memset(out_sketch_feature, 0, sizeof(*out_sketch_feature));

    CodexAppendDebugFile("mode=external_sketch_fixed_module_with_projection");
    CodexAppendDebugFile("feature_branch=profile_json_sketch_only_on_named_planes_with_projection");

    status = CodexFindNamedDatumPlaneReferenceSelection(solid, place_plane_name, &place_plane_sel, stage_log, sizeof(stage_log));
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "find_named_place_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFindNamedDatumPlaneReferenceSelection(solid, orient_plane_name, &orient_plane_sel, stage_log, sizeof(stage_log));
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "find_named_orient_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexSelectionToSurface(place_plane_sel, solid, &place_plane_surface);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_sec_plane_surface", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexSelectionToSurface(orient_plane_sel, solid, &orient_plane_surface);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_orient_plane_surface", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexCopySurfaceSelectionOfficial(solid, place_plane_surface, &place_plane_tree_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "copy_sec_plane_sel_official", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexCopySurfaceSelectionOfficial(solid, orient_plane_surface, &orient_plane_tree_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "copy_orient_plane_sel_official", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "alloc_root", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CURVE, &e_feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_feature_type_curve", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_CURVE_TYPE, PRO_CURVE_TYPE_SKETCHED, &e_curve_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_curve_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_curve_type_sketched", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_SECTION, &e_std_section);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "add_std_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &e_std_sec_setup_plane);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_section, NULL, e_std_sec_setup_plane);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "add_std_sec_setup_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(place_plane_tree_sel, &sketch_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_PLANE, &e_std_sec_plane);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(e_std_sec_plane, sketch_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, PRO_SEC_VIEW_DIR_SIDE_ONE, &e_std_sec_plane_view_dir);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_view_dir);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_view_dir", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, CodexPlaceholderOrientDirChoose(place_plane_sel, orient_plane_sel), &e_std_sec_plane_orient_dir);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_orient_dir);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_orient_dir", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionToReference(orient_plane_tree_sel, &orient_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_PLANE_ORIENT_REF, &e_std_sec_plane_orient_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElementReferenceSet(e_std_sec_plane_orient_ref, orient_plane_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_orient_ref);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_std_sec_orient_ref", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlCurrentGet(&current_model);
    if (status == PRO_TK_NO_ERROR) status = ProMdlToModelitem(current_model, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    if (status == PRO_TK_NO_ERROR) opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &sketch_feature, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "create_incomplete_sketch_feature", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureElemtreeExtract(&sketch_feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree);
    if (status == PRO_TK_NO_ERROR) status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR)
    {
        path_items_nested[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[0].path_item.elem_id = PRO_E_STD_SECTION;
        path_items_nested[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[1].path_item.elem_id = PRO_E_SKETCHER;
        status = ProElempathDataSet(sketch_path, path_items_nested, 2);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "get_sketch_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFindNamedProjectionPlaneSelection(solid, orient_plane_name, &proj_refs[0]);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "prepare_rectangle_proj_ref0", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProSectionEntityFromProjection(section, proj_refs[0], &projected_ref_ids[0]);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "project_polygon_ref0", status);
        CodexCheckpointDebug(stage_log);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexProjectSecondaryReferencePlane(
            solid,
            section,
            projection_place_plane_name != NULL ? projection_place_plane_name : place_plane_name,
            orient_plane_name,
            &projected_ref_ids[1]);
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "prepare_rectangle_proj_ref1", status);
        CodexCheckpointDebug(stage_log);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        CodexAppendStageStatus(stage_log, sizeof(stage_log), "project_polygon_ref1", status);
        CodexCheckpointDebug(stage_log);
    }
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendText(stage_log, sizeof(stage_log), "; project_polygon_ref1_optional_skip");
        CodexCheckpointDebug(stage_log);
        status = PRO_TK_NO_ERROR;
    }

    status = CodexPopulateSectionForBuilder(section, CodexBuildProfileJsonSection, 0.0, 0.0);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "build_profile_json_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementSpecialvalueSet(sketch_element, (ProAppData)section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "set_sketch_section_back", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
    if (status == PRO_TK_NO_ERROR)
    {
        redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
        status = ProFeatureWithoptionsRedefine(&comp_path, &sketch_feature, created_elemtree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "redefine_sketch_feature", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    if (out_sketch_feature != NULL)
    {
        *out_sketch_feature = sketch_feature;
    }

cleanup:
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", stage_log[0] != '\0' ? stage_log : "; no debug generated");
    }
    if (redefine_opts != NULL) ProArrayFree((ProArray *)&redefine_opts);
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (sketch_path != NULL) ProElempathFree(&sketch_path);
    if (created_elemtree != NULL) ProFeatureElemtreeFree(&sketch_feature, created_elemtree);
    if (root != NULL) ProElementFree(&root);
    if (model_sel != NULL) ProSelectionFree(&model_sel);
    if (place_plane_tree_sel != NULL) ProSelectionFree(&place_plane_tree_sel);
    if (orient_plane_tree_sel != NULL) ProSelectionFree(&orient_plane_tree_sel);
    if (proj_refs[0] != NULL) ProSelectionFree(&proj_refs[0]);
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    return status;
}

static ProError CodexCreateProfileJsonSketchCutOnNamedPlanes(
    ProSolid solid,
    double height,
    const wchar_t *place_plane_name,
    const wchar_t *projection_place_plane_name,
    const wchar_t *orient_plane_name,
    int std_direction_value,
    int material_side_value,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProErrorlist sketch_errors;
    ProFeature sketch_feature;
    char sketch_log[768] = "";
    char cut_log[768] = "";

    memset(&sketch_errors, 0, sizeof(sketch_errors));
    memset(&sketch_feature, 0, sizeof(sketch_feature));
    if (out_errors != NULL) memset(out_errors, 0, sizeof(*out_errors));

    status = CodexCreateProfileJsonSketchOnlyFeatureOnNamedPlanes(
        solid,
        place_plane_name,
        projection_place_plane_name,
        orient_plane_name,
        &sketch_feature,
        &sketch_errors,
        sketch_log,
        sizeof(sketch_log));
    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexCreateExternalSketchCut(
            solid,
            &sketch_feature,
            height,
            std_direction_value,
            material_side_value,
            out_errors,
            cut_log,
            sizeof(cut_log));
    }
    else if (out_errors != NULL && sketch_errors.error_number > 0)
    {
        out_errors->error_number = sketch_errors.error_number;
        out_errors->error_list = NULL;
    }

    if (debug_log != NULL && debug_log_size > 0)
    {
        if (status == PRO_TK_NO_ERROR)
        {
            if (sketch_log[0] != '\0' && cut_log[0] != '\0')
            {
                snprintf(debug_log, debug_log_size, "%s; sketch_pipeline=%s", cut_log, sketch_log);
            }
            else
            {
                snprintf(debug_log, debug_log_size, "%s", cut_log[0] != '\0' ? cut_log : sketch_log);
            }
        }
        else
        {
            if (sketch_log[0] != '\0' && cut_log[0] != '\0')
            {
                snprintf(debug_log, debug_log_size, "%s; cut_pipeline=%s", sketch_log, cut_log);
            }
            else
            {
                snprintf(debug_log, debug_log_size, "%s", sketch_log[0] != '\0' ? sketch_log : cut_log);
            }
        }
    }

    return status;
}

static ProError CodexCreateCylinderFeature(
    ProSolid solid,
    double diameter,
    double height,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    return CodexCreateSketchExtrudeFeature(
        solid,
        diameter,
        0.0,
        height,
        0,
        PRO_FEAT_FIRST_FEAT,
        CodexBuildCircleSection,
        NULL,
        NULL,
        "cylinder",
        "build_cylinder_section",
        out_errors,
        debug_log,
        debug_log_size);
}

static ProError CodexCreateHexPrismFeature(
    ProSolid solid,
    double size,
    double height,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    return CodexCreateSketchExtrudeFeature(
        solid,
        size,
        0.0,
        height,
        0,
        PRO_FEAT_FIRST_FEAT,
        CodexBuildHexagonSection,
        NULL,
        NULL,
        "hex_prism",
        "build_hexagon_section",
        out_errors,
        debug_log,
        debug_log_size);
}

static ProError CodexCreateLPrismFeature(
    ProSolid solid,
    double length,
    double width,
    double height,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    return CodexCreateSketchExtrudeFeature(
        solid,
        length,
        width,
        height,
        0,
        PRO_FEAT_FIRST_FEAT,
        CodexBuildLSection,
        NULL,
        NULL,
        "l_prism",
        "build_l_section",
        out_errors,
        debug_log,
        debug_log_size);
}

static ProError CodexCreateBracketFeature(
    ProSolid solid,
    double length,
    double width,
    double height,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    return CodexCreateSketchExtrudeFeature(
        solid,
        length,
        width,
        height,
        0,
        PRO_FEAT_FIRST_FEAT,
        CodexBuildBracketSection,
        NULL,
        NULL,
        "bracket",
        "build_bracket_section",
        out_errors,
        debug_log,
        debug_log_size);
}

static ProError CodexCreateBracketSecondFeaturePlaceholder(
    ProSolid solid,
    double length,
    double width,
    double height,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProMdl current_model = NULL;
    ProModelitem model_item;
    ProFeature feature;
    ProFeatureCreateOptions *opts = NULL;
    ProFeatureCreateOptions *redefine_opts = NULL;
    ProElement root = NULL;
    ProElement e_feature_type = NULL;
    ProElement e_feature_form = NULL;
    ProElement e_ext_surf_cut_solid_type = NULL;
    ProElement e_remove_material = NULL;
    ProElement e_std_ext_depth = NULL;
    ProElement e_ext_depth_from = NULL;
    ProElement e_ext_depth_from_type = NULL;
    ProElement e_ext_depth_from_value = NULL;
    ProElement e_ext_depth_to = NULL;
    ProElement e_ext_depth_to_type = NULL;
    ProElement e_ext_depth_to_value = NULL;
    ProElement e_std_section = NULL;
    ProElement e_std_sec_setup_plane = NULL;
    ProElement created_elemtree = NULL;
    ProElement sketch_element = NULL;
    ProElempath sketch_path = NULL;
    ProElempathItem path_items_nested[2];
    ProSection cur_sec = NULL;
    ProAsmcomppath comp_path;
    ProAsmcomppath *comp_path_ptr = NULL;
    char last_step[192] = "";
    char mode_line[160];
    char context_line[320];
    char solid_name_a[PRO_NAME_SIZE] = "";
    ProMdlType solid_type = PRO_MDL_UNUSED;
    ProMdlName solid_name;
    ProMdl owner = NULL;
    ProModelitem place_item;
    ProModelitem orient_item;
    CodexFeaturePresenceContext feature_context;
    double depth_value = 8.0;
    double rect_length = 20.0;
    double rect_width = 12.0;
    int orient_dir = PRO_SEC_ORIENT_DIR_UP;

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&comp_path, 0, sizeof(comp_path));
    memset(&place_item, 0, sizeof(place_item));
    memset(&orient_item, 0, sizeof(orient_item));
    memset(&feature_context, 0, sizeof(feature_context));
    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }

    CodexComputeBracketSecondaryProfile(length, width, height, &rect_length, &rect_width, &depth_value);

    snprintf(mode_line, sizeof(mode_line), "mode=official_second_feature_placeholder");
    CodexAppendDebugFile(mode_line);
    snprintf(mode_line, sizeof(mode_line), "feature_branch=second_placeholder; rect=%.3fx%.3f; depth=%.3f", rect_length, rect_width, depth_value);
    CodexAppendDebugFile(mode_line);

    status = CodexFindModelPlaneSurfaceSelections(solid, &place_plane_sel, &orient_plane_sel);
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProMdlTypeGet((ProMdl)solid, &solid_type);
    if (status == PRO_TK_NO_ERROR) status = ProMdlNameGet((ProMdl)solid, solid_name);
    if (status == PRO_TK_NO_ERROR) ProWstringToString(solid_name_a, solid_name);
    snprintf(
        context_line,
        sizeof(context_line),
        "second_placeholder_context_solid=status:%d(%s);type:%d;name:%s",
        status,
        CodexErrorLabel(status),
        (int)solid_type,
        solid_name_a[0] != '\0' ? solid_name_a : "(unknown)");
    CodexAppendDebugFile(context_line);
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    orient_dir = CodexPlaceholderOrientDirChoose(place_plane_sel, orient_plane_sel);

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    CodexDebugStepStatusLine("second_placeholder_alloc_root", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_FEATURE_TYPE, &e_feature_type);
    CodexDebugStepStatusLine("second_placeholder_set_feature_type_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_feature_type, PRO_FEAT_PROTRUSION);
    CodexDebugStepStatusLine("second_placeholder_set_feature_type_value", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_type);
    CodexDebugStepStatusLine("second_placeholder_set_feature_type_add", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_FEATURE_FORM, &e_feature_form);
    CodexDebugStepStatusLine("second_placeholder_set_feature_form_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_feature_form, PRO_EXTRUDE);
    CodexDebugStepStatusLine("second_placeholder_set_feature_form_value", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_form);
    CodexDebugStepStatusLine("second_placeholder_set_feature_form_add", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_SURF_CUT_SOLID_TYPE, &e_ext_surf_cut_solid_type);
    CodexDebugStepStatusLine("second_placeholder_set_solid_type_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_ext_surf_cut_solid_type, PRO_EXT_FEAT_TYPE_SOLID);
    CodexDebugStepStatusLine("second_placeholder_set_solid_type_value", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_ext_surf_cut_solid_type);
    CodexDebugStepStatusLine("second_placeholder_set_solid_type_add", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_REMOVE_MATERIAL, &e_remove_material);
    CodexDebugStepStatusLine("second_placeholder_set_material_side_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_remove_material, PRO_EXT_MATERIAL_ADD);
    CodexDebugStepStatusLine("second_placeholder_set_material_side_value", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_remove_material);
    CodexDebugStepStatusLine("second_placeholder_set_material_side_add", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SECTION, &e_std_section);
    CodexDebugStepStatusLine("second_placeholder_add_std_section_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_section);
    CodexDebugStepStatusLine("second_placeholder_add_std_section_add", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &e_std_sec_setup_plane);
    CodexDebugStepStatusLine("second_placeholder_add_setup_plane_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_section, NULL, e_std_sec_setup_plane);
    CodexDebugStepStatusLine("second_placeholder_add_setup_plane_add", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = CodexElemtreeValueElementAdd(e_std_sec_setup_plane, PRO_E_STD_SEC_PLANE, PRO_VALUE_TYPE_SELECTION, (ProAppData)place_plane_sel);
    CodexDebugStepStatusLine("second_placeholder_set_sec_plane_direct", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR)
    {
        int view_dir = PRO_SEC_VIEW_DIR_SIDE_ONE;
        status = CodexElemtreeValueElementAdd(e_std_sec_setup_plane, PRO_E_STD_SEC_PLANE_VIEW_DIR, PRO_VALUE_TYPE_INT, (ProAppData)&view_dir);
    }
    CodexDebugStepStatusLine("second_placeholder_set_view_dir_direct", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexElemtreeValueElementAdd(e_std_sec_setup_plane, PRO_E_STD_SEC_PLANE_ORIENT_DIR, PRO_VALUE_TYPE_INT, (ProAppData)&orient_dir);
    }
    CodexDebugStepStatusLine("second_placeholder_set_orient_dir_direct", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = CodexElemtreeValueElementAdd(e_std_sec_setup_plane, PRO_E_STD_SEC_PLANE_ORIENT_REF, PRO_VALUE_TYPE_SELECTION, (ProAppData)orient_plane_sel);
    CodexDebugStepStatusLine("second_placeholder_set_orient_ref_direct", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_EXT_DEPTH, &e_std_ext_depth);
    CodexDebugStepStatusLine("second_placeholder_add_depth_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_ext_depth);
    CodexDebugStepStatusLine("second_placeholder_add_depth_add", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM, &e_ext_depth_from);
    CodexDebugStepStatusLine("second_placeholder_add_depth_from_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_ext_depth, NULL, e_ext_depth_from);
    CodexDebugStepStatusLine("second_placeholder_add_depth_from_add", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM_TYPE, &e_ext_depth_from_type);
    CodexDebugStepStatusLine("second_placeholder_set_depth_from_type_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_ext_depth_from_type, PRO_EXT_DEPTH_FROM_BLIND);
    CodexDebugStepStatusLine("second_placeholder_set_depth_from_type_value", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_from, NULL, e_ext_depth_from_type);
    CodexDebugStepStatusLine("second_placeholder_set_depth_from_type_add", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM_VALUE, &e_ext_depth_from_value);
    CodexDebugStepStatusLine("second_placeholder_set_depth_from_value_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElementDoubleSet(e_ext_depth_from_value, depth_value);
    CodexDebugStepStatusLine("second_placeholder_set_depth_from_value_value", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_from, NULL, e_ext_depth_from_value);
    CodexDebugStepStatusLine("second_placeholder_set_depth_from_value_add", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_TO, &e_ext_depth_to);
    CodexDebugStepStatusLine("second_placeholder_add_depth_to_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_ext_depth, NULL, e_ext_depth_to);
    CodexDebugStepStatusLine("second_placeholder_add_depth_to_add", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_TO_TYPE, &e_ext_depth_to_type);
    CodexDebugStepStatusLine("second_placeholder_set_depth_to_type_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_ext_depth_to_type, PRO_EXT_DEPTH_TO_BLIND);
    CodexDebugStepStatusLine("second_placeholder_set_depth_to_type_value", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_to, NULL, e_ext_depth_to_type);
    CodexDebugStepStatusLine("second_placeholder_set_depth_to_type_add", status, last_step, sizeof(last_step));

    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_TO_VALUE, &e_ext_depth_to_value);
    CodexDebugStepStatusLine("second_placeholder_set_depth_to_value_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElementDoubleSet(e_ext_depth_to_value, 0.0);
    CodexDebugStepStatusLine("second_placeholder_set_depth_to_value_value", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_to, NULL, e_ext_depth_to_value);
    CodexDebugStepStatusLine("second_placeholder_set_depth_to_value_add", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProMdlCurrentGet(&current_model);
    CodexDebugStepStatusLine("second_placeholder_prepare_current_model", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProMdlToModelitem(current_model, &model_item);
    CodexDebugStepStatusLine("second_placeholder_prepare_model_item", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    CodexDebugStepStatusLine("second_placeholder_prepare_model_sel", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    CodexDebugStepStatusLine("second_placeholder_prepare_opts_alloc", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR)
    {
        opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
        status = PRO_TK_NO_ERROR;
    }
    CodexDebugStepStatusLine("second_placeholder_prepare_opts_value", status, last_step, sizeof(last_step));

    snprintf(
        context_line,
        sizeof(context_line),
        "second_placeholder_context_fresh_objects=%d",
        (root != NULL && model_sel != NULL && opts != NULL) ? 1 : 0);
    CodexAppendDebugFile(context_line);

    if (status == PRO_TK_NO_ERROR) status = ProSelectionModelitemGet(model_sel, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProModelitemMdlGet(&model_item, &owner);
    if (status == PRO_TK_NO_ERROR && ProModelitemNameGet(&model_item, solid_name) == PRO_TK_NO_ERROR)
    {
        ProWstringToString(solid_name_a, solid_name);
    }
    snprintf(
        context_line,
        sizeof(context_line),
        "second_placeholder_context_model_sel=status:%d(%s);id:%d;type:%d;name:%s;owner_match:%d",
        status,
        CodexErrorLabel(status),
        model_item.id,
        model_item.type,
        solid_name_a[0] != '\0' ? solid_name_a : "(unnamed)",
        owner == (ProMdl)solid ? 1 : 0);
    CodexAppendDebugFile(context_line);
    if (status != PRO_TK_NO_ERROR || owner != (ProMdl)solid)
    {
        status = PRO_TK_BAD_INPUTS;
        CodexAppendDebugFile("second_placeholder_context_short_circuit=model_sel_owner_mismatch");
        goto cleanup;
    }

    CodexLogSelectionContext("second_placeholder_context_place_plane", place_plane_sel, solid);
    CodexLogSelectionContext("second_placeholder_context_orient_plane", orient_plane_sel, solid);

    status = ProSelectionModelitemGet(place_plane_sel, &place_item);
    if (status == PRO_TK_NO_ERROR) status = ProModelitemMdlGet(&place_item, &owner);
    if (status != PRO_TK_NO_ERROR || owner != (ProMdl)solid)
    {
        CodexAppendDebugFile("second_placeholder_context_short_circuit=place_plane_owner_mismatch");
        if (status == PRO_TK_NO_ERROR) status = PRO_TK_BAD_INPUTS;
        goto cleanup;
    }

    status = ProSelectionModelitemGet(orient_plane_sel, &orient_item);
    if (status == PRO_TK_NO_ERROR) status = ProModelitemMdlGet(&orient_item, &owner);
    if (status != PRO_TK_NO_ERROR || owner != (ProMdl)solid)
    {
        CodexAppendDebugFile("second_placeholder_context_short_circuit=orient_plane_owner_mismatch");
        if (status == PRO_TK_NO_ERROR) status = PRO_TK_BAD_INPUTS;
        goto cleanup;
    }

    status = ProSolidFeatVisit(solid, CodexVisitFeaturePresence, NULL, &feature_context);
    snprintf(
        context_line,
        sizeof(context_line),
        "second_placeholder_context_non_csys_features=status:%d(%s);public:%d;non_csys:%d;has_non_csys:%d",
        status,
        CodexErrorLabel(status),
        feature_context.public_feature_count,
        feature_context.non_csys_public_feature_count,
        feature_context.non_csys_public_feature_count > 0 ? 1 : 0);
    CodexAppendDebugFile(context_line);
    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_NOT_FOUND)
    {
        goto cleanup;
    }
    if (feature_context.non_csys_public_feature_count <= 0)
    {
        status = PRO_TK_BAD_INPUTS;
        CodexAppendDebugFile("second_placeholder_context_short_circuit=no_non_csys_host_feature");
        goto cleanup;
    }

    CodexAppendDebugFile("second_placeholder_prepare_create_args=ready");
    memset(&feature, 0, sizeof(feature));
    memset(&errors, 0, sizeof(errors));
    CodexAppendDebugFile("second_placeholder_prepare_create_state=feature_zeroed;errors_zeroed");
    CodexAppendDebugFile("second_placeholder_enter_create_call=1");
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    CodexDebugStepStatusLine("second_placeholder_create_attempt", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProFeatureElemtreeExtract(&feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree);
    CodexDebugStepStatusLine("second_placeholder_extract_tree", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    path_items_nested[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
    path_items_nested[0].path_item.elem_id = PRO_E_STD_SECTION;
    path_items_nested[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
    path_items_nested[1].path_item.elem_id = PRO_E_SKETCHER;

    status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR) status = ProElempathDataSet(sketch_path, path_items_nested, 2);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&cur_sec);
    CodexDebugStepStatusLine("second_placeholder_get_cur_sec", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexPopulateRectangleSectionEntities(cur_sec, rect_length, rect_width);
    CodexDebugStepStatusLine("second_placeholder_build_rect", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("second_placeholder_rollback_point=before_section_finalize");
        goto cleanup;
    }

    status = CodexFinalizeSectionWithTrace("second_placeholder", cur_sec, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("second_placeholder_rollback_point=before_redefine");
        goto cleanup;
    }

    CodexAppendDebugFile("second_placeholder_closed_section_ready=1");

    status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
    CodexDebugStepStatusLine("second_placeholder_prepare_redefine_path", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
    CodexDebugStepStatusLine("second_placeholder_prepare_redefine_opts", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR)
    {
        redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
        status = ProFeatureWithoptionsRedefine(&comp_path, &feature, created_elemtree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    }
    CodexDebugStepStatusLine("second_placeholder_redefine", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("second_placeholder_rollback_point=before_redefine_commit");
    }
    else
    {
        CodexAppendDebugFile("second_placeholder_second_feature_ready=1");
    }

cleanup:
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", last_step[0] != '\0' ? last_step : "; no debug generated");
    }

    if (redefine_opts != NULL) ProArrayFree((ProArray *)&redefine_opts);
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    if (sketch_path != NULL) ProElempathFree(&sketch_path);
    if (created_elemtree != NULL) ProFeatureElemtreeFree(&feature, created_elemtree);
    if (root != NULL) ProElementFree(&root);
    if (model_sel != NULL) ProSelectionFree(&model_sel);

    return status;
}

static ProError CodexCreateBracketSecondFeatureStagedSketch(
    ProSolid solid,
    double length,
    double width,
    double height,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProSelection place_plane_tree_sel = NULL;
    ProSelection orient_plane_tree_sel = NULL;
    ProSelection proj_place_plane_sel = NULL;
    ProSelection proj_orient_plane_sel = NULL;
    ProSelection datum_proj_refs[2] = {NULL, NULL};
    ProSelection *sketch_refs = NULL;
    ProSelection proj_edge_refs[2] = {NULL, NULL};
    ProSurface place_plane_surface = NULL;
    ProSurface orient_plane_surface = NULL;
    ProSurface proj_place_plane_surface = NULL;
    ProMdl current_model = NULL;
    ProReference sketch_plane_ref = NULL;
    ProReference orient_plane_ref = NULL;
    ProModelitem model_item;
    ProFeature feature;
    ProFeatureCreateOptions *opts = NULL;
    ProFeatureCreateOptions *redefine_opts = NULL;
    ProElement root = NULL;
    ProElement feature_type = NULL;
    ProElement curve_type = NULL;
    ProElement std_section = NULL;
    ProElement setup_plane = NULL;
    ProElement sec_plane = NULL;
    ProElement view_dir_elem = NULL;
    ProElement orient_dir_elem = NULL;
    ProElement orient_ref = NULL;
    ProElement created_elemtree = NULL;
    ProElement sketch_element = NULL;
    ProSection cur_sec = NULL;
    ProAsmcomppath comp_path;
    ProElempath sketch_path = NULL;
    ProElempathItem path_items_nested[2];
    char last_step[192] = "";
    char mode_line[160];
    double rect_length = 20.0;
    double rect_width = 12.0;
    double depth_value = 8.0;
    int projected_ref_ids[2] = {-1, -1};
    int orient_dir = PRO_SEC_ORIENT_DIR_UP;
    int view_dir = PRO_SEC_VIEW_DIR_SIDE_ONE;
    ProErrorlist ext_errors;
    char ext_debug[256] = "";

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&comp_path, 0, sizeof(comp_path));
    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }
    memset(&ext_errors, 0, sizeof(ext_errors));

    CodexComputeBracketSecondaryProfile(length, width, height, &rect_length, &rect_width, &depth_value);

    snprintf(mode_line, sizeof(mode_line), "mode=official_second_feature_staged_sketch");
    CodexAppendDebugFile(mode_line);
    snprintf(mode_line, sizeof(mode_line), "feature_branch=second_staged_sketch; rect=%.3fx%.3f", rect_length, rect_width);
    CodexAppendDebugFile(mode_line);

    status = CodexFindDefaultDatumPlaneSelections(solid, &place_plane_sel, &orient_plane_sel);
    CodexDebugStepStatusLine("second_staged_find_default_planes", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindModelPlaneSurfaceSelections(solid, &place_plane_sel, &orient_plane_sel);
    }
    CodexDebugStepStatusLine("second_staged_find_planes", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    orient_dir = CodexPlaceholderOrientDirChoose(place_plane_sel, orient_plane_sel);

    status = CodexSelectionToSurface(place_plane_sel, solid, &place_plane_surface);
    CodexDebugStepStatusLine("second_staged_get_sec_plane_surface", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexSelectionToSurface(orient_plane_sel, solid, &orient_plane_surface);
    CodexDebugStepStatusLine("second_staged_get_orient_plane_surface", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexFindProjectionSurfaceAndEdges(solid, &proj_place_plane_sel, &proj_edge_refs[0], &proj_edge_refs[1]);
    CodexDebugStepStatusLine("second_staged_find_projection_refs", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindProjectionEdgesAcrossSolid(solid, &proj_edge_refs[0], &proj_edge_refs[1]);
        CodexDebugStepStatusLine("second_staged_find_projection_refs_global", status, last_step, sizeof(last_step));
    }
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindNamedSurfaceSelection(solid, L"TOP", &datum_proj_refs[0]);
        CodexDebugStepStatusLine("second_staged_find_datum_proj_ref0", status, last_step, sizeof(last_step));
        if (status == PRO_TK_NO_ERROR)
        {
            status = CodexFindNamedSurfaceSelection(solid, L"RIGHT", &datum_proj_refs[1]);
            CodexDebugStepStatusLine("second_staged_find_datum_proj_ref1", status, last_step, sizeof(last_step));
        }
        if (status == PRO_TK_NO_ERROR)
        {
            proj_edge_refs[0] = datum_proj_refs[0];
            proj_edge_refs[1] = datum_proj_refs[1];
            datum_proj_refs[0] = NULL;
            datum_proj_refs[1] = NULL;
            CodexAppendDebugFile("second_staged_projection_ref_mode=datum_intersections");
        }
    }
    if (status == PRO_TK_NO_ERROR && proj_place_plane_sel != NULL)
    {
        status = CodexSelectionToSurface(proj_place_plane_sel, solid, &proj_place_plane_surface);
        CodexDebugStepStatusLine("second_staged_get_projection_surface", status, last_step, sizeof(last_step));
    }
    if (status == PRO_TK_NO_ERROR && proj_place_plane_sel == NULL)
    {
        CodexAppendDebugFile("second_staged_projection_surface_mode=global_edge_pool");
    }
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexCopySurfaceSelectionOfficial(solid, place_plane_surface, &place_plane_tree_sel);
    CodexDebugStepStatusLine("second_staged_copy_sec_plane_sel_official", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexCopySurfaceSelectionOfficial(solid, orient_plane_surface, &orient_plane_tree_sel);
    CodexDebugStepStatusLine("second_staged_copy_orient_plane_sel_official", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    sketch_refs = (ProSelection *)calloc(2, sizeof(ProSelection));
    if (sketch_refs == NULL)
    {
        status = PRO_TK_OUT_OF_MEMORY;
        CodexDebugStepStatusLine("second_staged_alloc_sketch_refs", status, last_step, sizeof(last_step));
        goto cleanup;
    }
    status = ProSelectionCopy(place_plane_tree_sel, &sketch_refs[0]);
    CodexDebugStepStatusLine("second_staged_copy_sketch_ref0", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProSelectionCopy(orient_plane_tree_sel, &sketch_refs[1]);
    CodexDebugStepStatusLine("second_staged_copy_sketch_ref1", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    CodexDebugStepStatusLine("second_staged_alloc_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CURVE, &feature_type);
    CodexDebugStepStatusLine("second_staged_set_feature_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(root, NULL, feature_type);
    CodexDebugStepStatusLine("second_staged_link_feature_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexElementInt(PRO_E_CURVE_TYPE, PRO_CURVE_TYPE_SKETCHED, &curve_type);
    CodexDebugStepStatusLine("second_staged_set_curve_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(root, NULL, curve_type);
    CodexDebugStepStatusLine("second_staged_link_curve_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProElementAlloc(PRO_E_STD_SECTION, &std_section);
    CodexDebugStepStatusLine("second_staged_add_std_section_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(root, NULL, std_section);
    CodexDebugStepStatusLine("second_staged_link_std_section_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &setup_plane);
    CodexDebugStepStatusLine("second_staged_add_setup_plane_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(std_section, NULL, setup_plane);
    CodexDebugStepStatusLine("second_staged_link_setup_plane_shell", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProSelectionToReference(place_plane_tree_sel, &sketch_plane_ref);
    CodexDebugStepStatusLine("second_staged_sec_plane_to_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElementAlloc(PRO_E_STD_SEC_PLANE, &sec_plane);
    CodexDebugStepStatusLine("second_staged_set_sec_plane_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElementReferenceSet(sec_plane, sketch_plane_ref);
    CodexDebugStepStatusLine("second_staged_set_sec_plane_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(setup_plane, NULL, sec_plane);
    CodexDebugStepStatusLine("second_staged_set_sec_plane_direct", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, view_dir, &view_dir_elem);
    CodexDebugStepStatusLine("second_staged_set_view_dir_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(setup_plane, NULL, view_dir_elem);
    CodexDebugStepStatusLine("second_staged_set_view_dir_direct", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, orient_dir, &orient_dir_elem);
    CodexDebugStepStatusLine("second_staged_set_orient_dir_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(setup_plane, NULL, orient_dir_elem);
    CodexDebugStepStatusLine("second_staged_set_orient_dir_direct", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProSelectionToReference(orient_plane_tree_sel, &orient_plane_ref);
    CodexDebugStepStatusLine("second_staged_orient_ref_to_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElementAlloc(PRO_E_STD_SEC_PLANE_ORIENT_REF, &orient_ref);
    CodexDebugStepStatusLine("second_staged_set_orient_ref_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElementReferenceSet(orient_ref, orient_plane_ref);
    CodexDebugStepStatusLine("second_staged_set_orient_ref_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(setup_plane, NULL, orient_ref);
    CodexDebugStepStatusLine("second_staged_set_orient_ref_direct", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    CodexDebugStepStatusLine("second_staged_link_setup_plane", PRO_TK_NO_ERROR, last_step, sizeof(last_step));
    CodexAppendDebugFile("second_staged_skip_precreate_sketcher=1");
    CodexDebugStepStatusLine("second_staged_link_std_section_shell", PRO_TK_NO_ERROR, last_step, sizeof(last_step));
    CodexAppendDebugFile("second_staged_curve_tree_ready=0(NO_ERROR)");
    status = PRO_TK_NO_ERROR;
    CodexDebugStepStatusLine("second_staged_build_curve_tree", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProMdlCurrentGet(&current_model);
    CodexDebugStepStatusLine("second_staged_prepare_current_model", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProMdlToModelitem(current_model, &model_item);
    CodexDebugStepStatusLine("second_staged_prepare_model_item", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    CodexDebugStepStatusLine("second_staged_prepare_model_sel", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    CodexDebugStepStatusLine("second_staged_prepare_opts", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR)
    {
        opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
        status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    }
    CodexDebugStepStatusLine("second_staged_create_sketch_feature", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProFeatureElemtreeExtract(&feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree);
    CodexDebugStepStatusLine("second_staged_extract_tree", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR)
    {
        path_items_nested[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[0].path_item.elem_id = PRO_E_STD_SECTION;
        path_items_nested[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[1].path_item.elem_id = PRO_E_SKETCHER;
        status = ProElempathDataSet(sketch_path, path_items_nested, 2);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&cur_sec);
    CodexDebugStepStatusLine("second_staged_get_cur_sec", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    CodexDebugStepStatusLine("second_staged_collect_proj_edges", PRO_TK_NO_ERROR, last_step, sizeof(last_step));

    status = ProSectionEntityFromProjection(cur_sec, proj_edge_refs[0], &projected_ref_ids[0]);
    CodexDebugStepStatusLine("second_staged_project_ref0", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProSectionEntityFromProjection(cur_sec, proj_edge_refs[1], &projected_ref_ids[1]);
    CodexDebugStepStatusLine("second_staged_project_ref1", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexPopulateRectangleSectionEntities(cur_sec, rect_length, rect_width);
    CodexDebugStepStatusLine("second_staged_build_rect", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("second_staged_rollback_point=before_section_finalize");
        goto cleanup;
    }

    status = CodexFinalizeSectionWithTrace("second_staged", cur_sec, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("second_staged_rollback_point=before_redefine");
        goto cleanup;
    }

    CodexAppendDebugFile("second_staged_proof_checkpoint=section_ready");
    CodexAppendDebugFile("second_staged_next_checkpoint=redefine_sketch_feature");
    status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
    CodexDebugStepStatusLine("second_staged_prepare_redefine_path", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("second_staged_rollback_point=before_redefine");
        goto cleanup;
    }

    status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
    CodexDebugStepStatusLine("second_staged_prepare_redefine_opts", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("second_staged_rollback_point=before_redefine");
        goto cleanup;
    }

    redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
    status = ProFeatureWithoptionsRedefine(&comp_path, &feature, created_elemtree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    CodexDebugStepStatusLine("second_staged_redefine_sketch_feature", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("second_staged_rollback_point=before_redefine_commit");
        goto cleanup;
    }

    CodexAppendDebugFile("second_staged_sketch_geometry_persisted=1");
    CodexAppendDebugFile("second_staged_handoff_ready=1");
    CodexAppendDebugFile("second_staged_handoff_family=bracket");
    CodexAppendDebugFile("second_staged_handoff_next_capability=external_sketch_protrusion");
    status = CodexCreateExternalSketchProtrusion(
        solid,
        &feature,
        depth_value,
        &ext_errors,
        ext_debug,
        sizeof(ext_debug));
    if (status == PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("second_staged_external_sketch_protrusion=1");
    }
    else
    {
        CodexDebugStepStatusLine("second_staged_external_sketch_protrusion", status, last_step, sizeof(last_step));
        if (ext_debug[0] != '\0')
        {
            CodexAppendDebugFile(ext_debug);
        }
    }

cleanup:
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", last_step[0] != '\0' ? last_step : "; no debug generated");
    }

    if (redefine_opts != NULL) ProArrayFree((ProArray *)&redefine_opts);
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (place_plane_tree_sel != NULL) ProSelectionFree(&place_plane_tree_sel);
    if (orient_plane_tree_sel != NULL) ProSelectionFree(&orient_plane_tree_sel);
    if (proj_place_plane_sel != NULL) ProSelectionFree(&proj_place_plane_sel);
    if (proj_orient_plane_sel != NULL) ProSelectionFree(&proj_orient_plane_sel);
    if (datum_proj_refs[0] != NULL) ProSelectionFree(&datum_proj_refs[0]);
    if (datum_proj_refs[1] != NULL) ProSelectionFree(&datum_proj_refs[1]);
    if (proj_edge_refs[0] != NULL) ProSelectionFree(&proj_edge_refs[0]);
    if (proj_edge_refs[1] != NULL) ProSelectionFree(&proj_edge_refs[1]);
    if (sketch_refs != NULL)
    {
        if (sketch_refs[0] != NULL) ProSelectionFree(&sketch_refs[0]);
        if (sketch_refs[1] != NULL) ProSelectionFree(&sketch_refs[1]);
        free(sketch_refs);
    }
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    if (sketch_path != NULL) ProElempathFree(&sketch_path);
    if (created_elemtree != NULL) ProFeatureElemtreeFree(&feature, created_elemtree);
    if (root != NULL) ProElementFree(&root);
    if (model_sel != NULL) ProSelectionFree(&model_sel);

    return status;
}

static ProError CodexCreatePhoneCameraIslandFeature(
    ProSolid solid,
    double phone_length,
    double phone_width,
    double camera_length,
    double camera_width,
    double camera_height,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProSelection place_plane_tree_sel = NULL;
    ProSelection orient_plane_tree_sel = NULL;
    ProSelection proj_place_plane_sel = NULL;
    ProSelection datum_proj_refs[2] = {NULL, NULL};
    ProSelection proj_edge_refs[2] = {NULL, NULL};
    ProSurface place_plane_surface = NULL;
    ProSurface orient_plane_surface = NULL;
    ProSurface proj_place_plane_surface = NULL;
    ProMdl current_model = NULL;
    ProReference sketch_plane_ref = NULL;
    ProReference orient_plane_ref = NULL;
    ProModelitem model_item;
    ProFeature feature;
    ProFeatureCreateOptions *opts = NULL;
    ProFeatureCreateOptions *redefine_opts = NULL;
    ProElement root = NULL;
    ProElement feature_type = NULL;
    ProElement curve_type = NULL;
    ProElement std_section = NULL;
    ProElement setup_plane = NULL;
    ProElement sec_plane = NULL;
    ProElement view_dir_elem = NULL;
    ProElement orient_dir_elem = NULL;
    ProElement orient_ref = NULL;
    ProElement created_elemtree = NULL;
    ProElement sketch_element = NULL;
    ProSection cur_sec = NULL;
    ProAsmcomppath comp_path;
    ProElempath sketch_path = NULL;
    ProElempathItem path_items_nested[2];
    char last_step[192] = "";
    char mode_line[192];
    double rect_length = 24.0;
    double rect_width = 18.0;
    double depth_value = 2.0;
    double rect_origin_x = 0.0;
    double rect_origin_y = 0.0;
    int projected_ref_ids[2] = {-1, -1};
    int orient_dir = PRO_SEC_ORIENT_DIR_UP;
    int view_dir = PRO_SEC_VIEW_DIR_SIDE_ONE;
    ProErrorlist ext_errors;
    char ext_debug[256] = "";

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&comp_path, 0, sizeof(comp_path));
    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }
    memset(&ext_errors, 0, sizeof(ext_errors));

    CodexComputePhoneCameraIslandProfile(
        phone_length,
        phone_width,
        camera_length,
        camera_width,
        camera_height,
        &rect_origin_x,
        &rect_origin_y,
        &rect_length,
        &rect_width,
        &depth_value);

    snprintf(mode_line, sizeof(mode_line), "mode=phone_camera_island_staged_sketch");
    CodexAppendDebugFile(mode_line);
    snprintf(
        mode_line,
        sizeof(mode_line),
        "feature_branch=phone_camera_island; rect=%.3fx%.3f; origin=%.3f,%.3f; depth=%.3f",
        rect_length,
        rect_width,
        rect_origin_x,
        rect_origin_y,
        depth_value);
    CodexAppendDebugFile(mode_line);

    status = CodexFindDefaultDatumPlaneSelections(solid, &place_plane_sel, &orient_plane_sel);
    CodexDebugStepStatusLine("phone_camera_find_default_planes", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindModelPlaneSurfaceSelections(solid, &place_plane_sel, &orient_plane_sel);
    }
    CodexDebugStepStatusLine("phone_camera_find_planes", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    orient_dir = CodexPlaceholderOrientDirChoose(place_plane_sel, orient_plane_sel);

    status = CodexFindLargestPlanarSurfaceAndEdges(solid, &proj_place_plane_sel, &proj_edge_refs[0], &proj_edge_refs[1]);
    CodexDebugStepStatusLine("phone_camera_find_largest_body_plane", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindProjectionSurfaceAndEdges(solid, &proj_place_plane_sel, &proj_edge_refs[0], &proj_edge_refs[1]);
    }
    CodexDebugStepStatusLine("phone_camera_find_projection_refs", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindProjectionEdgesAcrossSolid(solid, &proj_edge_refs[0], &proj_edge_refs[1]);
        CodexDebugStepStatusLine("phone_camera_find_projection_refs_global", status, last_step, sizeof(last_step));
    }
    if (status != PRO_TK_NO_ERROR)
    {
        status = CodexFindNamedSurfaceSelection(solid, L"TOP", &datum_proj_refs[0]);
        CodexDebugStepStatusLine("phone_camera_find_datum_proj_ref0", status, last_step, sizeof(last_step));
        if (status == PRO_TK_NO_ERROR)
        {
            status = CodexFindNamedSurfaceSelection(solid, L"RIGHT", &datum_proj_refs[1]);
            CodexDebugStepStatusLine("phone_camera_find_datum_proj_ref1", status, last_step, sizeof(last_step));
        }
        if (status == PRO_TK_NO_ERROR)
        {
            proj_edge_refs[0] = datum_proj_refs[0];
            proj_edge_refs[1] = datum_proj_refs[1];
            datum_proj_refs[0] = NULL;
            datum_proj_refs[1] = NULL;
            CodexAppendDebugFile("phone_camera_projection_ref_mode=datum_intersections");
        }
    }
    if (status == PRO_TK_NO_ERROR && proj_place_plane_sel != NULL)
    {
        status = CodexSelectionToSurface(proj_place_plane_sel, solid, &proj_place_plane_surface);
        CodexDebugStepStatusLine("phone_camera_get_projection_surface", status, last_step, sizeof(last_step));
    }
    if (status == PRO_TK_NO_ERROR && proj_place_plane_sel == NULL)
    {
        CodexAppendDebugFile("phone_camera_projection_surface_mode=global_edge_pool");
    }
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    if (proj_place_plane_sel != NULL)
    {
        if (place_plane_sel != NULL)
        {
            ProSelectionFree(&place_plane_sel);
        }
        status = ProSelectionCopy(proj_place_plane_sel, &place_plane_sel);
        CodexDebugStepStatusLine("phone_camera_use_projection_surface_as_place_plane", status, last_step, sizeof(last_step));
        if (status != PRO_TK_NO_ERROR)
        {
            goto cleanup;
        }
        CodexAppendDebugFile("phone_camera_place_plane_mode=body_surface");
    }

    status = CodexSelectionToSurface(place_plane_sel, solid, &place_plane_surface);
    CodexDebugStepStatusLine("phone_camera_get_sec_plane_surface", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexSelectionToSurface(orient_plane_sel, solid, &orient_plane_surface);
    CodexDebugStepStatusLine("phone_camera_get_orient_plane_surface", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexCopySurfaceSelectionOfficial(solid, place_plane_surface, &place_plane_tree_sel);
    CodexDebugStepStatusLine("phone_camera_copy_sec_plane_sel_official", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexCopySurfaceSelectionOfficial(solid, orient_plane_surface, &orient_plane_tree_sel);
    CodexDebugStepStatusLine("phone_camera_copy_orient_plane_sel_official", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    CodexDebugStepStatusLine("phone_camera_alloc_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexElementInt(PRO_E_FEATURE_TYPE, PRO_FEAT_CURVE, &feature_type);
    CodexDebugStepStatusLine("phone_camera_set_feature_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(root, NULL, feature_type);
    CodexDebugStepStatusLine("phone_camera_link_feature_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexElementInt(PRO_E_CURVE_TYPE, PRO_CURVE_TYPE_SKETCHED, &curve_type);
    CodexDebugStepStatusLine("phone_camera_set_curve_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(root, NULL, curve_type);
    CodexDebugStepStatusLine("phone_camera_link_curve_type", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProElementAlloc(PRO_E_STD_SECTION, &std_section);
    CodexDebugStepStatusLine("phone_camera_add_std_section_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(root, NULL, std_section);
    CodexDebugStepStatusLine("phone_camera_link_std_section_root", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &setup_plane);
    CodexDebugStepStatusLine("phone_camera_add_setup_plane_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(std_section, NULL, setup_plane);
    CodexDebugStepStatusLine("phone_camera_link_setup_plane_shell", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProSelectionToReference(place_plane_tree_sel, &sketch_plane_ref);
    CodexDebugStepStatusLine("phone_camera_sec_plane_to_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElementAlloc(PRO_E_STD_SEC_PLANE, &sec_plane);
    CodexDebugStepStatusLine("phone_camera_set_sec_plane_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElementReferenceSet(sec_plane, sketch_plane_ref);
    CodexDebugStepStatusLine("phone_camera_set_sec_plane_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(setup_plane, NULL, sec_plane);
    CodexDebugStepStatusLine("phone_camera_set_sec_plane_direct", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, view_dir, &view_dir_elem);
    CodexDebugStepStatusLine("phone_camera_set_view_dir_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(setup_plane, NULL, view_dir_elem);
    CodexDebugStepStatusLine("phone_camera_set_view_dir_direct", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, orient_dir, &orient_dir_elem);
    CodexDebugStepStatusLine("phone_camera_set_orient_dir_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(setup_plane, NULL, orient_dir_elem);
    CodexDebugStepStatusLine("phone_camera_set_orient_dir_direct", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProSelectionToReference(orient_plane_tree_sel, &orient_plane_ref);
    CodexDebugStepStatusLine("phone_camera_orient_ref_to_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElementAlloc(PRO_E_STD_SEC_PLANE_ORIENT_REF, &orient_ref);
    CodexDebugStepStatusLine("phone_camera_set_orient_ref_alloc", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElementReferenceSet(orient_ref, orient_plane_ref);
    CodexDebugStepStatusLine("phone_camera_set_orient_ref_ref", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProElemtreeElementAdd(setup_plane, NULL, orient_ref);
    CodexDebugStepStatusLine("phone_camera_set_orient_ref_direct", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProMdlCurrentGet(&current_model);
    CodexDebugStepStatusLine("phone_camera_prepare_current_model", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProMdlToModelitem(current_model, &model_item);
    CodexDebugStepStatusLine("phone_camera_prepare_model_item", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    CodexDebugStepStatusLine("phone_camera_prepare_model_sel", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    CodexDebugStepStatusLine("phone_camera_prepare_opts", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR)
    {
        opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
        status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    }
    CodexDebugStepStatusLine("phone_camera_create_sketch_feature", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProFeatureElemtreeExtract(&feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree);
    CodexDebugStepStatusLine("phone_camera_extract_tree", status, last_step, sizeof(last_step));
    if (status == PRO_TK_NO_ERROR) status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR)
    {
        path_items_nested[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[0].path_item.elem_id = PRO_E_STD_SECTION;
        path_items_nested[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
        path_items_nested[1].path_item.elem_id = PRO_E_SKETCHER;
        status = ProElempathDataSet(sketch_path, path_items_nested, 2);
    }
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&cur_sec);
    CodexDebugStepStatusLine("phone_camera_get_cur_sec", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProSectionEntityFromProjection(cur_sec, proj_edge_refs[0], &projected_ref_ids[0]);
    CodexDebugStepStatusLine("phone_camera_project_ref0", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProSectionEntityFromProjection(cur_sec, proj_edge_refs[1], &projected_ref_ids[1]);
    CodexDebugStepStatusLine("phone_camera_project_ref1", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexPopulateRectangleSectionEntitiesAt(cur_sec, rect_origin_x, rect_origin_y, rect_length, rect_width);
    CodexDebugStepStatusLine("phone_camera_build_rect", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = CodexFinalizeSectionWithTrace("phone_camera", cur_sec, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
    CodexDebugStepStatusLine("phone_camera_prepare_redefine_path", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
    CodexDebugStepStatusLine("phone_camera_prepare_redefine_opts", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
    status = ProFeatureWithoptionsRedefine(&comp_path, &feature, created_elemtree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    CodexDebugStepStatusLine("phone_camera_redefine_sketch_feature", status, last_step, sizeof(last_step));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    CodexAppendDebugFile("phone_camera_sketch_geometry_persisted=1");
    status = CodexCreateExternalSketchProtrusion(
        solid,
        &feature,
        depth_value,
        &ext_errors,
        ext_debug,
        sizeof(ext_debug));
    if (status == PRO_TK_NO_ERROR)
    {
        CodexAppendDebugFile("phone_camera_island_created=1");
    }
    else
    {
        CodexDebugStepStatusLine("phone_camera_external_sketch_protrusion", status, last_step, sizeof(last_step));
        if (ext_debug[0] != '\0')
        {
            CodexAppendDebugFile(ext_debug);
        }
    }

cleanup:
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", last_step[0] != '\0' ? last_step : "; no debug generated");
    }

    if (redefine_opts != NULL) ProArrayFree((ProArray *)&redefine_opts);
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (place_plane_tree_sel != NULL) ProSelectionFree(&place_plane_tree_sel);
    if (orient_plane_tree_sel != NULL) ProSelectionFree(&orient_plane_tree_sel);
    if (proj_place_plane_sel != NULL) ProSelectionFree(&proj_place_plane_sel);
    if (datum_proj_refs[0] != NULL) ProSelectionFree(&datum_proj_refs[0]);
    if (datum_proj_refs[1] != NULL) ProSelectionFree(&datum_proj_refs[1]);
    if (proj_edge_refs[0] != NULL) ProSelectionFree(&proj_edge_refs[0]);
    if (proj_edge_refs[1] != NULL) ProSelectionFree(&proj_edge_refs[1]);
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    if (sketch_path != NULL) ProElempathFree(&sketch_path);
    if (created_elemtree != NULL) ProFeatureElemtreeFree(&feature, created_elemtree);
    if (root != NULL) ProElementFree(&root);
    if (model_sel != NULL) ProSelectionFree(&model_sel);

    return status;
}

static ProError CodexCreateBracketRibFeature(
    ProSolid solid,
    double length,
    double width,
    double height,
    ProErrorlist *out_errors,
    char *debug_log,
    size_t debug_log_size)
{
    return CodexCreateSketchExtrudeFeature(
        solid,
        length,
        width,
        height,
        0,
        PRO_FEAT_PROTRUSION,
        CodexBuildRibSection,
        NULL,
        NULL,
        "bracket_rib_external",
        "build_rib_section",
        out_errors,
        debug_log,
        debug_log_size);

    ProError status;
    ProErrorlist errors;
    ProSelection model_sel = NULL;
    ProSelection place_plane_sel = NULL;
    ProSelection orient_plane_sel = NULL;
    ProModelitem model_item;
    ProFeature feature;
    ProFeatureCreateOptions *opts = NULL;
    ProFeatureCreateOptions *redefine_opts = NULL;
    ProElement root = NULL;
    ProElement e_feature_type = NULL;
    ProElement e_feature_form = NULL;
    ProElement e_ext_surf_cut_solid_type = NULL;
    ProElement e_remove_material = NULL;
    ProElement e_std_ext_depth = NULL;
    ProElement e_ext_depth_from = NULL;
    ProElement e_ext_depth_from_type = NULL;
    ProElement e_ext_depth_from_value = NULL;
    ProElement e_ext_depth_to = NULL;
    ProElement e_ext_depth_to_type = NULL;
    ProElement e_ext_depth_to_value = NULL;
    ProElement e_std_section = NULL;
    ProElement e_std_sec_setup_plane = NULL;
    ProElement e_std_sec_plane = NULL;
    ProElement e_std_sec_plane_view_dir = NULL;
    ProElement e_std_sec_plane_orient_dir = NULL;
    ProElement e_std_sec_plane_orient_ref = NULL;
    ProElement created_elemtree = NULL;
    ProElement sketch_element = NULL;
    ProElempath sketch_path = NULL;
    ProElempathItem path_items_nested[2];
    ProSection cur_sec = NULL;
    ProSection precheck_section = NULL;
    ProSectionShape precheck_shape = PRO_SECSHAPE_EMPTY;
    ProIntlist precheck_entity_ids = NULL;
    int precheck_entity_count = 0;
    ProAsmcomppath comp_path;
    char stage_log[1024] = "";
    char mode_line[160];
    char precheck_fragment[160];
    double depth_value = 120.0;

    memset(&errors, 0, sizeof(errors));
    memset(&feature, 0, sizeof(feature));
    memset(&comp_path, 0, sizeof(comp_path));
    if (out_errors != NULL)
    {
        memset(out_errors, 0, sizeof(*out_errors));
    }

    if (height > 0.0)
    {
        depth_value = height;
    }

    snprintf(mode_line, sizeof(mode_line), "mode=official_sample_testextrude_bracket_rib");
    CodexAppendDebugFile(mode_line);
    snprintf(mode_line, sizeof(mode_line), "feature_branch=bracket_rib; primary=%.3f; secondary=%.3f; depth=%.3f", length, width, depth_value);
    CodexAppendDebugFile(mode_line);

    status = CodexFindModelPlaneSurfaceSelections(solid, &place_plane_sel, &orient_plane_sel);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "precheck_rib_inputs", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexBuildRibSection(&precheck_section, length, width);
    if (status == PRO_TK_NO_ERROR) status = ProSectionShapeGet(precheck_section, &precheck_shape);
    if (status == PRO_TK_NO_ERROR) status = ProSectionEntityIdsGet(precheck_section, &precheck_entity_ids, &precheck_entity_count);
    if (status == PRO_TK_NO_ERROR && precheck_shape == PRO_SECSHAPE_EMPTY) status = PRO_TK_GENERAL_ERROR;
    if (status == PRO_TK_NO_ERROR && precheck_entity_count <= 0) status = PRO_TK_GENERAL_ERROR;
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "precheck_rib_section", status);
    if (status == PRO_TK_NO_ERROR)
    {
        snprintf(
            precheck_fragment,
            sizeof(precheck_fragment),
            "; rib_precheck_shape=%d; rib_precheck_entities=%d",
            (int)precheck_shape,
            precheck_entity_count);
        CodexAppendText(stage_log, sizeof(stage_log), precheck_fragment);
    }
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProElementAlloc(PRO_E_FEATURE_TREE, &root);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_alloc_root", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_FEATURE_TYPE, &e_feature_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_feature_type, PRO_FEAT_PROTRUSION);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_set_feature_type", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_FEATURE_FORM, &e_feature_form);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_feature_form, PRO_EXTRUDE);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_feature_form);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_set_feature_form", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_EXT_SURF_CUT_SOLID_TYPE, PRO_EXT_FEAT_TYPE_SOLID, &e_ext_surf_cut_solid_type);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_ext_surf_cut_solid_type);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_set_solid_type", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_REMOVE_MATERIAL, PRO_EXT_MATERIAL_ADD, &e_remove_material);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_remove_material);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_set_material_side", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SECTION, &e_std_section);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_section);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_add_std_section", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_SEC_SETUP_PLANE, &e_std_sec_setup_plane);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_section, NULL, e_std_sec_setup_plane);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_add_setup_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = CodexElementSelection(PRO_E_STD_SEC_PLANE, place_plane_sel, &e_std_sec_plane);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_set_sec_plane", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_PLANE_VIEW_DIR, PRO_SEC_VIEW_DIR_SIDE_ONE, &e_std_sec_plane_view_dir);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_view_dir);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_set_view_dir", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = CodexElementInt(PRO_E_STD_SEC_PLANE_ORIENT_DIR, PRO_SEC_ORIENT_DIR_UP, &e_std_sec_plane_orient_dir);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_orient_dir);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_set_orient_dir", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = CodexElementSelection(PRO_E_STD_SEC_PLANE_ORIENT_REF, orient_plane_sel, &e_std_sec_plane_orient_ref);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_sec_setup_plane, NULL, e_std_sec_plane_orient_ref);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_set_orient_ref", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_STD_EXT_DEPTH, &e_std_ext_depth);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(root, NULL, e_std_ext_depth);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM, &e_ext_depth_from);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_ext_depth, NULL, e_ext_depth_from);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM_TYPE, &e_ext_depth_from_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_ext_depth_from_type, PRO_EXT_DEPTH_FROM_BLIND);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_from, NULL, e_ext_depth_from_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_FROM_VALUE, &e_ext_depth_from_value);
    if (status == PRO_TK_NO_ERROR) status = ProElementDoubleSet(e_ext_depth_from_value, depth_value);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_from, NULL, e_ext_depth_from_value);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_TO, &e_ext_depth_to);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_std_ext_depth, NULL, e_ext_depth_to);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_TO_TYPE, &e_ext_depth_to_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementIntegerSet(e_ext_depth_to_type, PRO_EXT_DEPTH_TO_BLIND);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_to, NULL, e_ext_depth_to_type);
    if (status == PRO_TK_NO_ERROR) status = ProElementAlloc(PRO_E_EXT_DEPTH_TO_VALUE, &e_ext_depth_to_value);
    if (status == PRO_TK_NO_ERROR) status = ProElementDoubleSet(e_ext_depth_to_value, 0.0);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementAdd(e_ext_depth_to, NULL, e_ext_depth_to_value);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_add_depth", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProMdlToModelitem((ProMdl)solid, &model_item);
    if (status == PRO_TK_NO_ERROR) status = ProSelectionAlloc(NULL, &model_item, &model_sel);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&opts);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT;
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_prepare_create", status);
    CodexCheckpointDebug(stage_log);
    if (status == PRO_TK_NO_ERROR) status = ProFeatureWithoptionsCreate(model_sel, root, opts, PRO_REGEN_NO_FLAGS, &feature, &errors);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_create_attempt", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = ProFeatureElemtreeExtract(&feature, NULL, PRO_FEAT_EXTRACT_NO_OPTS, &created_elemtree);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_extract_tree", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    path_items_nested[0].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
    path_items_nested[0].path_item.elem_id = PRO_E_STD_SECTION;
    path_items_nested[1].type = PRO_ELEM_PATH_ITEM_TYPE_ID;
    path_items_nested[1].path_item.elem_id = PRO_E_SKETCHER;

    status = ProElempathAlloc(&sketch_path);
    if (status == PRO_TK_NO_ERROR) status = ProElempathDataSet(sketch_path, path_items_nested, 2);
    if (status == PRO_TK_NO_ERROR) status = ProElemtreeElementGet(created_elemtree, sketch_path, &sketch_element);
    if (status == PRO_TK_NO_ERROR) status = ProElementSpecialvalueGet(sketch_element, NULL, (ProAppData *)&cur_sec);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_get_cur_sec", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexPopulateRibSectionEntities(cur_sec, length, width);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_copy_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    status = CodexFinalizeRibSection(cur_sec);
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_regenerate_section", status);
    CodexCheckpointDebug(stage_log);
    if (status != PRO_TK_NO_ERROR) goto cleanup;

    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_bind_sketcher", PRO_TK_NO_ERROR);
    CodexCheckpointDebug(stage_log);

    status = ProSelectionAsmcomppathGet(model_sel, &comp_path);
    if (status == PRO_TK_NO_ERROR)
    {
        status = ProArrayAlloc(1, sizeof(ProFeatureCreateOptions), 1, (ProArray *)&redefine_opts);
    }
    if (status == PRO_TK_NO_ERROR)
    {
        redefine_opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS;
        status = ProFeatureWithoptionsRedefine(&comp_path, &feature, created_elemtree, redefine_opts, PRO_REGEN_NO_FLAGS, &errors);
    }
    CodexAppendStageStatus(stage_log, sizeof(stage_log), "rib_redefine", status);
    CodexCheckpointDebug(stage_log);

cleanup:
    if (out_errors != NULL && errors.error_number > 0)
    {
        out_errors->error_number = errors.error_number;
        out_errors->error_list = NULL;
    }
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "%s", stage_log[0] != '\0' ? stage_log : "; no debug generated");
    }

    if (redefine_opts != NULL) ProArrayFree((ProArray *)&redefine_opts);
    if (opts != NULL) ProArrayFree((ProArray *)&opts);
    if (precheck_entity_ids != NULL) ProArrayFree((ProArray *)&precheck_entity_ids);
    if (precheck_section != NULL) ProSectionFree(&precheck_section);
    if (place_plane_sel != NULL) ProSelectionFree(&place_plane_sel);
    if (orient_plane_sel != NULL) ProSelectionFree(&orient_plane_sel);
    if (sketch_path != NULL) ProElempathFree(&sketch_path);
    if (created_elemtree != NULL) ProFeatureElemtreeFree(&feature, created_elemtree);
    if (root != NULL) ProElementFree(&root);
    if (model_sel != NULL) ProSelectionFree(&model_sel);

    return status;
}

static const wchar_t *CodexModelTypeLabel(ProMdlType type)
{
    switch (type)
    {
    case PRO_MDL_PART:
        return L"PART";
    case PRO_MDL_ASSEMBLY:
        return L"ASSEMBLY";
    case PRO_MDL_DRAWING:
        return L"DRAWING";
    case PRO_MDL_MFG:
        return L"MFG";
    case PRO_MDL_LAYOUT:
        return L"LAYOUT";
    case PRO_MDL_2DSECTION:
        return L"SECTION2D";
    case PRO_MDL_3DSECTION:
        return L"SECTION3D";
    default:
        return L"OTHER";
    }
}

static void CodexShowCurrentModelStatus(ProMdl model)
{
    ProError status;
    ProName model_name;
    ProMdlType model_type = PRO_MDL_UNUSED;
    wchar_t message[PRO_LINE_SIZE];

    status = ProMdlNameGet(model, model_name);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexShowMessage(L"Current model found, but name lookup failed.");
        return;
    }

    status = ProMdlTypeGet(model, &model_type);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexShowMessage(L"Current model found, but type lookup failed.");
        return;
    }

    swprintf(message, PRO_LINE_SIZE, L"Current model: %ls (%ls)", model_name, CodexModelTypeLabel(model_type));
    CodexShowMessage(message);
}

static int CodexShowModelCommand(uiCmdCmdId command, uiCmdValue *p_value, void *p_push_command_data)
{
    ProError status;
    ProMdl current_model;

    status = ProMdlCurrentGet(&current_model);
    if (status == PRO_TK_NO_ERROR)
    {
        CodexShowCurrentModelStatus(current_model);
    }
    else
    {
        CodexShowMessage(L"No active model in current Creo session.");
    }

    return 0;
}

static int CodexReadPendingJobCommand(uiCmdCmdId command, uiCmdValue *p_value, void *p_push_command_data)
{
    FILE *file = fopen(CODEX_QUEUE_FILE, "r");
    char line[512];
    char part_name[128] = "";
    char length[64] = "";
    char width[64] = "";
    char height[64] = "";
    char hole_diameter[64] = "";
    wchar_t message[PRO_LINE_SIZE];

    if (file == NULL)
    {
        CodexShowMessage(L"No pending copilot job found.");
        return 0;
    }

    while (fgets(line, sizeof(line), file) != NULL)
    {
        char *equals = strchr(line, '=');
        char *value;
        size_t len;

        if (equals == NULL)
        {
            continue;
        }

        *equals = '\0';
        value = equals + 1;
        len = strlen(value);
        while (len > 0 && (value[len - 1] == '\n' || value[len - 1] == '\r'))
        {
            value[len - 1] = '\0';
            len--;
        }

        if (strcmp(line, "part_name") == 0)
        {
            strncpy(part_name, value, sizeof(part_name) - 1);
        }
        else if (strcmp(line, "length") == 0)
        {
            strncpy(length, value, sizeof(length) - 1);
        }
        else if (strcmp(line, "width") == 0)
        {
            strncpy(width, value, sizeof(width) - 1);
        }
        else if (strcmp(line, "height") == 0)
        {
            strncpy(height, value, sizeof(height) - 1);
        }
        else if (strcmp(line, "hole_diameter") == 0)
        {
            strncpy(hole_diameter, value, sizeof(hole_diameter) - 1);
        }
    }

    fclose(file);

    if (part_name[0] == '\0')
    {
        CodexShowMessage(L"Pending job file was found, but it is incomplete.");
        return 0;
    }

    if (hole_diameter[0] != '\0')
    {
        swprintf(
            message,
            PRO_LINE_SIZE,
            L"Pending job: %S %Sx%Sx%S with hole %S",
            part_name,
            length,
            width,
            height,
            hole_diameter);
    }
    else
    {
        swprintf(
            message,
            PRO_LINE_SIZE,
            L"Pending job: %S %Sx%Sx%S",
            part_name,
            length,
            width,
            height);
    }

    CodexShowMessage(message);
    return 0;
}

static int CodexLaunchPromptScriptCommand(uiCmdCmdId command, uiCmdValue *p_value, void *p_push_command_data)
{
    wchar_t *prompt = NULL;
    ProError status = CodexPromptForNaturalLanguage(&prompt);

    if (status == PRO_TK_NO_ERROR && prompt != NULL && prompt[0] != L'\0')
    {
        ProError file_status = CodexWritePromptFile(prompt);
        if (file_status == PRO_TK_NO_ERROR)
        {
            ProError launch_status = CodexLaunchHotReloadWorker();
            if (launch_status == PRO_TK_NO_ERROR)
            {
                CodexShowMessage(L"Prompt queued. Hot reload worker launched.");
            }
            else
            {
                CodexShowMessage(L"Prompt queued, but failed to launch hot reload worker.");
            }
        }
        else
        {
            CodexShowMessage(L"Prompt dialog closed, but failed to write the prompt file.");
        }
    }
    else
    {
        CodexShowMessage(L"Prompt dialog canceled.");
    }

    if (prompt != NULL)
    {
        ProWstringFree(prompt);
    }
    return 0;
}

static int CodexLaunchServerScriptCommand(uiCmdCmdId command, uiCmdValue *p_value, void *p_push_command_data)
{
    ProError status = CodexLaunchPowerShellScript(CODEX_SERVER_SCRIPT);
    if (status == PRO_TK_NO_ERROR)
    {
        CodexShowMessage(L"Copilot server launch requested.");
    }
    else
    {
        CodexShowMessage(L"Failed to launch the Copilot server script.");
    }
    return 0;
}

static int CodexExtractActionValue(const char *line, const char *key, char *buffer, size_t buffer_size)
{
    const char *found = strstr(line, key);
    const char *value_start;
    const char *value_end;
    size_t value_len;

    if (found == NULL)
    {
        return 0;
    }

    value_start = found + strlen(key);
    value_end = strchr(value_start, ';');
    if (value_end == NULL)
    {
        value_end = value_start + strlen(value_start);
    }

    value_len = (size_t)(value_end - value_start);
    if (value_len >= buffer_size)
    {
        value_len = buffer_size - 1;
    }

    strncpy(buffer, value_start, value_len);
    buffer[value_len] = '\0';
    return 1;
}

typedef struct CodexQueuedActions
{
    char part_name[128];
    char analyze_current_solid[8];
    char datum_plane_reference[64];
    char datum_plane_offset[64];
    char datum_plane_mode[32];
    char datum_plane_chain_reference[64];
    char datum_plane_chain_offset1[64];
    char datum_plane_chain_offset2[64];
    char sketch_profile[32];
    char sketch_reference[64];
    char sketch_offset[64];
    char sketch_orient_reference[64];
    char sketch_orient_offset[64];
    char sketch_length[64];
    char sketch_width[64];
    char extrude_profile[32];
    char extrude_reference[64];
    char extrude_offset[64];
    char extrude_orient_reference[64];
    char extrude_orient_offset[64];
    char extrude_profile_json_file[PRO_PATH_SIZE];
    char extrude_length[64];
    char extrude_width[64];
    char extrude_height[64];
    char extrude_operation[16];
    int cut_action_count;
    char cut_profile[32];
    char cut_reference[64];
    char cut_offset[64];
    char cut_orient_reference[64];
    char cut_orient_offset[64];
    char cut_profile_json_file[PRO_PATH_SIZE];
    char cut_length[64];
    char cut_width[64];
    char cut_height[64];
    char cut_direction[32];
    char cut_material_side[32];
    struct
    {
        char profile[32];
        char reference[64];
        char offset[64];
        char orient_reference[64];
        char orient_offset[64];
        char profile_json_file[PRO_PATH_SIZE];
        char length[64];
        char width[64];
        char height[64];
        char direction[32];
        char material_side[32];
    } cut_actions[16];
    char plane_block_reference[64];
    char plane_block_offset[64];
    char plane_block_orient_reference[64];
    char plane_block_orient_offset[64];
    char plane_block_length[64];
    char plane_block_width[64];
    char plane_block_height[64];
    char test_custom_planes[8];
    char test_custom_plane_place[8];
    char test_custom_plane_orient[8];
    char test_custom_plane_aux[8];
    char bracket_length[64];
    char bracket_width[64];
    char bracket_height[64];
    char bracket_ribs[32];
    char phone_length[64];
    char phone_width[64];
    char phone_thickness[64];
    char phone_camera_length[64];
    char phone_camera_width[64];
    char phone_camera_height[64];
    char l_length[64];
    char l_width[64];
    char l_height[64];
    char hex_size[64];
    char hex_height[64];
    char block_length[64];
    char block_width[64];
    char block_height[64];
    char cylinder_diameter[64];
    char cylinder_height[64];
    char hole_diameter[64];
    char hole_count[32];
    char hole_spacing[64];
    char hole_placement[64];
    char slot_width[64];
    char slot_length[64];
    char slot2_width[64];
    char slot2_length[64];
    char slot_placement[64];
    char pattern_count[32];
    char pattern_spacing[64];
    char round_radius[64];
    char round2_radius[64];
    char chamfer_size[64];
    char reference_strategy[64];
    char save_name[128];
} CodexQueuedActions;

typedef struct CodexCapabilitySpec
{
    const char *action_name;
    const char *family_id;
    const char *status_label;
    const char *official_basis;
} CodexCapabilitySpec;

static const CodexCapabilitySpec CODEX_CAPABILITY_SPECS[] =
{
    {"create_part", "part_bootstrap", "ready", "Core Creo TOOLKIT application flow"},
    {"analyze_current_solid", "solid_analysis", "ready", "ProSolidBodySurfaceVisit/ProSurfaceContourVisit/ProGeomitemdataGet/ProSolidOutlineGet"},
    {"create_datum_plane", "datum_plane", "ready", "UgDatumCreate/TestDtmPln named planar reference offset plane"},
    {"create_origin_datum_plane", "origin_datum_plane", "ready", "TestDtmPln default csys-offset datum plane"},
    {"create_plane_offset_datum_plane", "plane_offset_datum_plane", "ready", "UgDatumCreate named plane offset datum plane"},
    {"create_two_offset_planes", "two_offset_planes", "ready", "UgDatumCreate chained plane offset datum planes"},
    {"create_plane_rectangle_sketch", "plane_rectangle_sketch", "ready", "UgDatumCreate/TestDtmPln + SketchFeatureCreate sketch-only rectangle feature"},
    {"create_rect_block", "solid_block", "ready", "UgSktFirstFeatureCreate/TestExtrude"},
    {"create_l_block", "solid_l_prism", "ready", "SketchFeatureCreate/TestExtrude + custom stable L-profile section"},
    {"create_hex_prism", "solid_hex_prism", "ready", "SketchFeatureCreate/TestExtrude + custom 2D polygon section"},
    {"create_plane_sketch_extrude", "plane_sketch_extrude", "ready", "UgDatumCreate/TestDtmPln + UgSktFirstFeatureCreate/SketchFeatureCreate external sketch protrusion"},
    {"create_plane_sketch_extrude_cut", "plane_sketch_extrude_cut", "ready", "UgDatumCreate/TestDtmPln + SketchFeatureCreate + UgSktExtrusionCut external sketch cut"},
    {"create_plane_sketch_extrude_json", "plane_sketch_extrude_json", "ready", "UgDatumCreate/TestDtmPln + SketchFeatureCreate + project profile_json brep-2d.v1 contract"},
    {"create_plane_sketch_extrude_cut_json", "plane_sketch_extrude_cut_json", "ready", "UgDatumCreate/TestDtmPln + SketchFeatureCreate + project profile_json brep-2d.v1 contract + external sketch cut"},
    {"create_block_on_new_planes", "block_on_new_planes", "ready", "plane offset datum creation + sketch-first external protrusion"},
    {"test_custom_planes", "custom_sketch_planes_preflight", "ready", "custom seed/path preflight only"},
    {"test_custom_plane_place", "custom_sketch_plane_place", "ready", "ugdatumcreate/TestDtmPln isolated place-plane validation"},
    {"test_custom_plane_orient", "custom_sketch_plane_orient", "ready", "ugdatumcreate/TestDtmPln isolated orient-plane validation"},
    {"test_custom_plane_aux", "custom_sketch_plane_aux", "ready", "ugdatumcreate/TestDtmPln isolated aux-plane validation"},
    {"create_block", "solid_block", "ready", "UgSktFirstFeatureCreate/TestExtrude"},
    {"create_circular_base", "solid_cylinder", "ready", "SketchFeatureCreate/TestExtrude"},
    {"create_cylinder", "solid_cylinder", "ready", "SketchFeatureCreate/TestExtrude"},
    {"create_u_bracket", "bracket_family", "ready", "UgSktFirstFeatureCreate/TestExtrude/SketchFeatureCreate"},
    {"create_bracket", "bracket_family", "ready", "UgSktFirstFeatureCreate/TestExtrude/SketchFeatureCreate"},
    {"create_phone_body", "phone_family", "ready", "UgSktFirstFeatureCreate/TestExtrude + staged sketch -> external sketch protrusion"},
    {"create_phone", "phone_family", "ready", "UgSktFirstFeatureCreate/TestExtrude + staged sketch -> external sketch protrusion"},
    {"create_centered_through_hole", "through_hole", "ready", "UgHoleCreate-style centered hole tree in current bridge"},
    {"create_through_hole", "through_hole", "planned", "UgHoleCreate"},
    {"create_centered_slot_cut", "slot_cut", "ready", "SketchFeatureCreate/TestExtrude + staged sketch -> external sketch cut"},
    {"cut_slot", "cut_slot", "ready", "SketchFeatureCreate/TestExtrude + staged sketch -> external sketch cut"},
    {"create_secondary_slot_cut", "slot_cut_secondary", "ready", "SketchFeatureCreate/TestExtrude + staged sketch -> external sketch cut"},
    {"pattern_hole", "pattern_hole", "planned", "Pattern samples + UgHoleCreate"},
    {"create_primary_round", "edge_round", "ready", "UgEdgeRoundCreate/UgRoundTemplate"},
    {"round_edge", "edge_round", "ready", "UgEdgeRoundCreate/UgRoundTemplate"},
    {"create_secondary_round", "edge_round_secondary", "ready", "UgEdgeRoundCreate/UgRoundTemplate"},
    {"chamfer_edge", "edge_chamfer", "planned", "UgEdgeChamferCreate"},
    {"save_current_model", "save_model", "ready", "Creo Toolkit save flow"},
    {"set_reference_strategy", "reference_strategy", "ready", "SKETCH_PLAYBOOK / official sketch references"}
};

static const CodexCapabilitySpec *CodexCapabilitySpecFind(const char *action_name)
{
    int i;

    if (action_name == NULL || action_name[0] == '\0')
    {
        return NULL;
    }

    for (i = 0; i < (int)(sizeof(CODEX_CAPABILITY_SPECS) / sizeof(CODEX_CAPABILITY_SPECS[0])); ++i)
    {
        if (strcmp(CODEX_CAPABILITY_SPECS[i].action_name, action_name) == 0)
        {
            return &CODEX_CAPABILITY_SPECS[i];
        }
    }

    return NULL;
}

typedef enum CodexExecutionMode
{
    CODEX_EXEC_MODE_BUILD_ONLY = 0,
    CODEX_EXEC_MODE_ANALYZE_ONLY = 1,
    CODEX_EXEC_MODE_ANALYZE_THEN_BUILD = 2
} CodexExecutionMode;

static void CodexQueuedActionsInit(CodexQueuedActions *actions)
{
    if (actions == NULL)
    {
        return;
    }

    memset(actions, 0, sizeof(*actions));
}

static void CodexQueuedActionsAppendCutAction(
    CodexQueuedActions *actions,
    const char *profile,
    const char *reference,
    const char *offset,
    const char *orient_reference,
    const char *orient_offset,
    const char *profile_json_file,
    const char *length,
    const char *width,
    const char *height,
    const char *direction,
    const char *material_side)
{
    int index;

    if (actions == NULL)
    {
        return;
    }

    if (actions->cut_action_count < 0)
    {
        actions->cut_action_count = 0;
    }

    if (actions->cut_action_count >= (int)(sizeof(actions->cut_actions) / sizeof(actions->cut_actions[0])))
    {
        return;
    }

    index = actions->cut_action_count++;
    if (profile != NULL) strncpy(actions->cut_actions[index].profile, profile, sizeof(actions->cut_actions[index].profile) - 1);
    if (reference != NULL) strncpy(actions->cut_actions[index].reference, reference, sizeof(actions->cut_actions[index].reference) - 1);
    if (offset != NULL) strncpy(actions->cut_actions[index].offset, offset, sizeof(actions->cut_actions[index].offset) - 1);
    if (orient_reference != NULL) strncpy(actions->cut_actions[index].orient_reference, orient_reference, sizeof(actions->cut_actions[index].orient_reference) - 1);
    if (orient_offset != NULL) strncpy(actions->cut_actions[index].orient_offset, orient_offset, sizeof(actions->cut_actions[index].orient_offset) - 1);
    if (profile_json_file != NULL) strncpy(actions->cut_actions[index].profile_json_file, profile_json_file, sizeof(actions->cut_actions[index].profile_json_file) - 1);
    if (length != NULL) strncpy(actions->cut_actions[index].length, length, sizeof(actions->cut_actions[index].length) - 1);
    if (width != NULL) strncpy(actions->cut_actions[index].width, width, sizeof(actions->cut_actions[index].width) - 1);
    if (height != NULL) strncpy(actions->cut_actions[index].height, height, sizeof(actions->cut_actions[index].height) - 1);
    if (direction != NULL) strncpy(actions->cut_actions[index].direction, direction, sizeof(actions->cut_actions[index].direction) - 1);
    if (material_side != NULL) strncpy(actions->cut_actions[index].material_side, material_side, sizeof(actions->cut_actions[index].material_side) - 1);
}

static void CodexResetAnalysisState(CodexSolidGeoReport *report)
{
    FILE *file = fopen(CODEX_MODEL_ANALYSIS_FILE, "w");
    if (report != NULL)
    {
        memset(report, 0, sizeof(*report));
    }
    if (file != NULL)
    {
        fputs("mode=analysis_reset\n", file);
        fclose(file);
    }
}

static CodexExecutionMode CodexDetermineExecutionMode(const CodexQueuedActions *actions)
{
    int has_build_action;

    if (actions == NULL)
    {
        return CODEX_EXEC_MODE_BUILD_ONLY;
    }

    has_build_action =
        CodexActionHasValue(actions->datum_plane_reference) ||
        CodexActionHasValue(actions->datum_plane_chain_reference) ||
        CodexActionHasValue(actions->sketch_reference) ||
        CodexActionHasValue(actions->extrude_reference) ||
        actions->cut_action_count > 0 ||
        CodexActionHasValue(actions->cut_reference) ||
        CodexActionHasValue(actions->plane_block_reference) ||
        CodexActionHasValue(actions->test_custom_planes) ||
        CodexActionHasValue(actions->test_custom_plane_place) ||
        CodexActionHasValue(actions->test_custom_plane_orient) ||
        CodexActionHasValue(actions->test_custom_plane_aux) ||
        CodexActionHasValue(actions->extrude_profile_json_file) ||
        CodexActionHasValue(actions->l_length) ||
        CodexActionHasValue(actions->hex_size) ||
        CodexActionHasValue(actions->phone_length) ||
        CodexActionHasValue(actions->bracket_length) ||
        CodexActionHasValue(actions->block_length) ||
        CodexActionHasValue(actions->cylinder_diameter) ||
        CodexActionHasValue(actions->hole_diameter) ||
        CodexActionHasValue(actions->slot_length) ||
        CodexActionHasValue(actions->pattern_count) ||
        CodexActionHasValue(actions->round_radius) ||
        CodexActionHasValue(actions->chamfer_size);

    if (CodexActionHasValue(actions->analyze_current_solid))
    {
        return has_build_action ? CODEX_EXEC_MODE_ANALYZE_THEN_BUILD : CODEX_EXEC_MODE_ANALYZE_ONLY;
    }

    return CODEX_EXEC_MODE_BUILD_ONLY;
}

static void CodexQueuedActionsConsumeLine(CodexQueuedActions *actions, const char *line)
{
    char action[64] = "";

    if (actions == NULL || line == NULL)
    {
        return;
    }

    if (!CodexExtractActionValue(line, "action=", action, sizeof(action)))
    {
        return;
    }

    if (strcmp(action, "create_part") == 0)
    {
        CodexExtractActionValue(line, "name=", actions->part_name, sizeof(actions->part_name));
    }
    else if (strcmp(action, "create_rect_block") == 0)
    {
        CodexExtractActionValue(line, "length=", actions->block_length, sizeof(actions->block_length));
        CodexExtractActionValue(line, "width=", actions->block_width, sizeof(actions->block_width));
        CodexExtractActionValue(line, "height=", actions->block_height, sizeof(actions->block_height));
    }
    else if (strcmp(action, "create_hex_prism") == 0)
    {
        CodexExtractActionValue(line, "size=", actions->hex_size, sizeof(actions->hex_size));
        CodexExtractActionValue(line, "height=", actions->hex_height, sizeof(actions->hex_height));
    }
    else if (strcmp(action, "create_l_block") == 0)
    {
        CodexExtractActionValue(line, "length=", actions->l_length, sizeof(actions->l_length));
        CodexExtractActionValue(line, "width=", actions->l_width, sizeof(actions->l_width));
        CodexExtractActionValue(line, "height=", actions->l_height, sizeof(actions->l_height));
    }
    else if (strcmp(action, "create_datum_plane") == 0)
    {
        strncpy(actions->datum_plane_mode, "plane", sizeof(actions->datum_plane_mode) - 1);
        CodexExtractActionValue(line, "reference=", actions->datum_plane_reference, sizeof(actions->datum_plane_reference));
        CodexExtractActionValue(line, "offset=", actions->datum_plane_offset, sizeof(actions->datum_plane_offset));
        CodexExtractActionValue(line, "mode=", actions->datum_plane_mode, sizeof(actions->datum_plane_mode));
    }
    else if (strcmp(action, "create_origin_datum_plane") == 0)
    {
        strncpy(actions->datum_plane_mode, "origin", sizeof(actions->datum_plane_mode) - 1);
        if (!CodexExtractActionValue(line, "axis=", actions->datum_plane_reference, sizeof(actions->datum_plane_reference)))
        {
            CodexExtractActionValue(line, "reference=", actions->datum_plane_reference, sizeof(actions->datum_plane_reference));
        }
        CodexExtractActionValue(line, "offset=", actions->datum_plane_offset, sizeof(actions->datum_plane_offset));
    }
    else if (strcmp(action, "create_plane_offset_datum_plane") == 0)
    {
        strncpy(actions->datum_plane_mode, "plane", sizeof(actions->datum_plane_mode) - 1);
        CodexExtractActionValue(line, "reference=", actions->datum_plane_reference, sizeof(actions->datum_plane_reference));
        CodexExtractActionValue(line, "offset=", actions->datum_plane_offset, sizeof(actions->datum_plane_offset));
    }
    else if (strcmp(action, "create_two_offset_planes") == 0)
    {
        strncpy(actions->datum_plane_mode, "plane_chain", sizeof(actions->datum_plane_mode) - 1);
        CodexExtractActionValue(line, "reference=", actions->datum_plane_chain_reference, sizeof(actions->datum_plane_chain_reference));
        CodexExtractActionValue(line, "offset1=", actions->datum_plane_chain_offset1, sizeof(actions->datum_plane_chain_offset1));
        CodexExtractActionValue(line, "offset2=", actions->datum_plane_chain_offset2, sizeof(actions->datum_plane_chain_offset2));
    }
    else if (strcmp(action, "create_plane_rectangle_sketch") == 0)
    {
        strncpy(actions->sketch_profile, "rectangle", sizeof(actions->sketch_profile) - 1);
        CodexExtractActionValue(line, "profile=", actions->sketch_profile, sizeof(actions->sketch_profile));
        CodexExtractActionValue(line, "reference=", actions->sketch_reference, sizeof(actions->sketch_reference));
        CodexExtractActionValue(line, "offset=", actions->sketch_offset, sizeof(actions->sketch_offset));
        CodexExtractActionValue(line, "orient_reference=", actions->sketch_orient_reference, sizeof(actions->sketch_orient_reference));
        CodexExtractActionValue(line, "orient_offset=", actions->sketch_orient_offset, sizeof(actions->sketch_orient_offset));
        CodexExtractActionValue(line, "length=", actions->sketch_length, sizeof(actions->sketch_length));
        CodexExtractActionValue(line, "width=", actions->sketch_width, sizeof(actions->sketch_width));
    }
    else if (strcmp(action, "create_plane_sketch_extrude") == 0)
    {
        strncpy(actions->extrude_operation, "add", sizeof(actions->extrude_operation) - 1);
        CodexExtractActionValue(line, "profile=", actions->extrude_profile, sizeof(actions->extrude_profile));
        CodexExtractActionValue(line, "reference=", actions->extrude_reference, sizeof(actions->extrude_reference));
        CodexExtractActionValue(line, "offset=", actions->extrude_offset, sizeof(actions->extrude_offset));
        CodexExtractActionValue(line, "orient_reference=", actions->extrude_orient_reference, sizeof(actions->extrude_orient_reference));
        CodexExtractActionValue(line, "orient_offset=", actions->extrude_orient_offset, sizeof(actions->extrude_orient_offset));
        CodexExtractActionValue(line, "length=", actions->extrude_length, sizeof(actions->extrude_length));
        CodexExtractActionValue(line, "width=", actions->extrude_width, sizeof(actions->extrude_width));
        CodexExtractActionValue(line, "height=", actions->extrude_height, sizeof(actions->extrude_height));
        if (!CodexActionHasValue(actions->extrude_profile))
        {
            strncpy(actions->extrude_profile, "rectangle", sizeof(actions->extrude_profile) - 1);
        }
    }
    else if (strcmp(action, "create_plane_sketch_extrude_cut") == 0)
    {
        CodexExtractActionValue(line, "profile=", actions->cut_profile, sizeof(actions->cut_profile));
        CodexExtractActionValue(line, "reference=", actions->cut_reference, sizeof(actions->cut_reference));
        CodexExtractActionValue(line, "offset=", actions->cut_offset, sizeof(actions->cut_offset));
        CodexExtractActionValue(line, "orient_reference=", actions->cut_orient_reference, sizeof(actions->cut_orient_reference));
        CodexExtractActionValue(line, "orient_offset=", actions->cut_orient_offset, sizeof(actions->cut_orient_offset));
        CodexExtractActionValue(line, "length=", actions->cut_length, sizeof(actions->cut_length));
        CodexExtractActionValue(line, "width=", actions->cut_width, sizeof(actions->cut_width));
        CodexExtractActionValue(line, "height=", actions->cut_height, sizeof(actions->cut_height));
        CodexExtractActionValue(line, "direction=", actions->cut_direction, sizeof(actions->cut_direction));
        CodexExtractActionValue(line, "material_side=", actions->cut_material_side, sizeof(actions->cut_material_side));
        if (!CodexActionHasValue(actions->cut_profile))
        {
            strncpy(actions->cut_profile, "rectangle", sizeof(actions->cut_profile) - 1);
        }
        CodexQueuedActionsAppendCutAction(
            actions,
            CodexActionHasValue(actions->cut_profile) ? actions->cut_profile : "rectangle",
            actions->cut_reference,
            actions->cut_offset,
            actions->cut_orient_reference,
            actions->cut_orient_offset,
            "",
            actions->cut_length,
            actions->cut_width,
            actions->cut_height,
            actions->cut_direction,
            actions->cut_material_side);
    }
    else if (strcmp(action, "create_plane_sketch_extrude_cut_json") == 0)
    {
        strncpy(actions->cut_profile, "profile_json", sizeof(actions->cut_profile) - 1);
        CodexExtractActionValue(line, "reference=", actions->cut_reference, sizeof(actions->cut_reference));
        CodexExtractActionValue(line, "offset=", actions->cut_offset, sizeof(actions->cut_offset));
        CodexExtractActionValue(line, "orient_reference=", actions->cut_orient_reference, sizeof(actions->cut_orient_reference));
        CodexExtractActionValue(line, "orient_offset=", actions->cut_orient_offset, sizeof(actions->cut_orient_offset));
        CodexExtractActionValue(line, "height=", actions->cut_height, sizeof(actions->cut_height));
        CodexExtractActionValue(line, "profile_json_file=", actions->cut_profile_json_file, sizeof(actions->cut_profile_json_file));
        CodexExtractActionValue(line, "direction=", actions->cut_direction, sizeof(actions->cut_direction));
        CodexExtractActionValue(line, "material_side=", actions->cut_material_side, sizeof(actions->cut_material_side));
        CodexQueuedActionsAppendCutAction(
            actions,
            "profile_json",
            actions->cut_reference,
            actions->cut_offset,
            actions->cut_orient_reference,
            actions->cut_orient_offset,
            actions->cut_profile_json_file,
            "",
            "",
            actions->cut_height,
            actions->cut_direction,
            actions->cut_material_side);
    }
    else if (strcmp(action, "create_plane_sketch_extrude_json") == 0)
    {
        strncpy(actions->extrude_operation, "add", sizeof(actions->extrude_operation) - 1);
        strncpy(actions->extrude_profile, "profile_json", sizeof(actions->extrude_profile) - 1);
        CodexExtractActionValue(line, "reference=", actions->extrude_reference, sizeof(actions->extrude_reference));
        CodexExtractActionValue(line, "offset=", actions->extrude_offset, sizeof(actions->extrude_offset));
        CodexExtractActionValue(line, "orient_reference=", actions->extrude_orient_reference, sizeof(actions->extrude_orient_reference));
        CodexExtractActionValue(line, "orient_offset=", actions->extrude_orient_offset, sizeof(actions->extrude_orient_offset));
        CodexExtractActionValue(line, "height=", actions->extrude_height, sizeof(actions->extrude_height));
        CodexExtractActionValue(line, "profile_json_file=", actions->extrude_profile_json_file, sizeof(actions->extrude_profile_json_file));
    }
    else if (strcmp(action, "create_block_on_new_planes") == 0)
    {
        CodexExtractActionValue(line, "reference=", actions->plane_block_reference, sizeof(actions->plane_block_reference));
        CodexExtractActionValue(line, "offset=", actions->plane_block_offset, sizeof(actions->plane_block_offset));
        CodexExtractActionValue(line, "orient_reference=", actions->plane_block_orient_reference, sizeof(actions->plane_block_orient_reference));
        CodexExtractActionValue(line, "orient_offset=", actions->plane_block_orient_offset, sizeof(actions->plane_block_orient_offset));
        CodexExtractActionValue(line, "length=", actions->plane_block_length, sizeof(actions->plane_block_length));
        CodexExtractActionValue(line, "width=", actions->plane_block_width, sizeof(actions->plane_block_width));
        CodexExtractActionValue(line, "height=", actions->plane_block_height, sizeof(actions->plane_block_height));
        strncpy(actions->extrude_profile, "rectangle", sizeof(actions->extrude_profile) - 1);
        strncpy(actions->extrude_reference, actions->plane_block_reference, sizeof(actions->extrude_reference) - 1);
        strncpy(actions->extrude_offset, actions->plane_block_offset, sizeof(actions->extrude_offset) - 1);
        strncpy(actions->extrude_orient_reference, actions->plane_block_orient_reference, sizeof(actions->extrude_orient_reference) - 1);
        strncpy(actions->extrude_orient_offset, actions->plane_block_orient_offset, sizeof(actions->extrude_orient_offset) - 1);
        strncpy(actions->extrude_length, actions->plane_block_length, sizeof(actions->extrude_length) - 1);
        strncpy(actions->extrude_width, actions->plane_block_width, sizeof(actions->extrude_width) - 1);
        strncpy(actions->extrude_height, actions->plane_block_height, sizeof(actions->extrude_height) - 1);
    }
    else if (strcmp(action, "analyze_current_solid") == 0)
    {
        strncpy(actions->analyze_current_solid, "1", sizeof(actions->analyze_current_solid) - 1);
    }
    else if (strcmp(action, "test_custom_planes") == 0)
    {
        strncpy(actions->test_custom_planes, "1", sizeof(actions->test_custom_planes) - 1);
    }
    else if (strcmp(action, "test_custom_plane_place") == 0)
    {
        strncpy(actions->test_custom_plane_place, "1", sizeof(actions->test_custom_plane_place) - 1);
    }
    else if (strcmp(action, "test_custom_plane_orient") == 0)
    {
        strncpy(actions->test_custom_plane_orient, "1", sizeof(actions->test_custom_plane_orient) - 1);
    }
    else if (strcmp(action, "test_custom_plane_aux") == 0)
    {
        strncpy(actions->test_custom_plane_aux, "1", sizeof(actions->test_custom_plane_aux) - 1);
    }
    else if (strcmp(action, "create_block") == 0)
    {
        CodexExtractActionValue(line, "length=", actions->block_length, sizeof(actions->block_length));
        CodexExtractActionValue(line, "width=", actions->block_width, sizeof(actions->block_width));
        CodexExtractActionValue(line, "height=", actions->block_height, sizeof(actions->block_height));
    }
    else if (strcmp(action, "create_circular_base") == 0)
    {
        CodexExtractActionValue(line, "diameter=", actions->cylinder_diameter, sizeof(actions->cylinder_diameter));
        CodexExtractActionValue(line, "height=", actions->cylinder_height, sizeof(actions->cylinder_height));
    }
    else if (strcmp(action, "create_u_bracket") == 0)
    {
        CodexExtractActionValue(line, "length=", actions->bracket_length, sizeof(actions->bracket_length));
        CodexExtractActionValue(line, "width=", actions->bracket_width, sizeof(actions->bracket_width));
        CodexExtractActionValue(line, "height=", actions->bracket_height, sizeof(actions->bracket_height));
        CodexExtractActionValue(line, "ribs=", actions->bracket_ribs, sizeof(actions->bracket_ribs));
    }
    else if (strcmp(action, "create_bracket") == 0)
    {
        CodexExtractActionValue(line, "length=", actions->bracket_length, sizeof(actions->bracket_length));
        CodexExtractActionValue(line, "width=", actions->bracket_width, sizeof(actions->bracket_width));
        CodexExtractActionValue(line, "height=", actions->bracket_height, sizeof(actions->bracket_height));
        CodexExtractActionValue(line, "ribs=", actions->bracket_ribs, sizeof(actions->bracket_ribs));
    }
    else if (strcmp(action, "create_phone_body") == 0)
    {
        CodexExtractActionValue(line, "length=", actions->phone_length, sizeof(actions->phone_length));
        CodexExtractActionValue(line, "width=", actions->phone_width, sizeof(actions->phone_width));
        CodexExtractActionValue(line, "thickness=", actions->phone_thickness, sizeof(actions->phone_thickness));
        CodexExtractActionValue(line, "camera_length=", actions->phone_camera_length, sizeof(actions->phone_camera_length));
        CodexExtractActionValue(line, "camera_width=", actions->phone_camera_width, sizeof(actions->phone_camera_width));
        CodexExtractActionValue(line, "camera_height=", actions->phone_camera_height, sizeof(actions->phone_camera_height));
    }
    else if (strcmp(action, "create_phone") == 0)
    {
        CodexExtractActionValue(line, "length=", actions->phone_length, sizeof(actions->phone_length));
        CodexExtractActionValue(line, "width=", actions->phone_width, sizeof(actions->phone_width));
        CodexExtractActionValue(line, "thickness=", actions->phone_thickness, sizeof(actions->phone_thickness));
        CodexExtractActionValue(line, "camera_length=", actions->phone_camera_length, sizeof(actions->phone_camera_length));
        CodexExtractActionValue(line, "camera_width=", actions->phone_camera_width, sizeof(actions->phone_camera_width));
        CodexExtractActionValue(line, "camera_height=", actions->phone_camera_height, sizeof(actions->phone_camera_height));
    }
    else if (strcmp(action, "create_cylinder") == 0)
    {
        CodexExtractActionValue(line, "diameter=", actions->cylinder_diameter, sizeof(actions->cylinder_diameter));
        CodexExtractActionValue(line, "height=", actions->cylinder_height, sizeof(actions->cylinder_height));
    }
    else if (strcmp(action, "create_through_hole") == 0)
    {
        CodexExtractActionValue(line, "diameter=", actions->hole_diameter, sizeof(actions->hole_diameter));
        CodexExtractActionValue(line, "count=", actions->hole_count, sizeof(actions->hole_count));
        CodexExtractActionValue(line, "spacing=", actions->hole_spacing, sizeof(actions->hole_spacing));
        CodexExtractActionValue(line, "placement=", actions->hole_placement, sizeof(actions->hole_placement));
    }
    else if (strcmp(action, "create_centered_through_hole") == 0)
    {
        CodexExtractActionValue(line, "diameter=", actions->hole_diameter, sizeof(actions->hole_diameter));
        CodexExtractActionValue(line, "count=", actions->hole_count, sizeof(actions->hole_count));
        CodexExtractActionValue(line, "spacing=", actions->hole_spacing, sizeof(actions->hole_spacing));
        CodexExtractActionValue(line, "placement=", actions->hole_placement, sizeof(actions->hole_placement));
    }
    else if (strcmp(action, "create_centered_slot_cut") == 0)
    {
        CodexExtractActionValue(line, "slot_width=", actions->slot_width, sizeof(actions->slot_width));
        CodexExtractActionValue(line, "slot_length=", actions->slot_length, sizeof(actions->slot_length));
        CodexExtractActionValue(line, "placement=", actions->slot_placement, sizeof(actions->slot_placement));
    }
    else if (strcmp(action, "cut_slot") == 0)
    {
        CodexExtractActionValue(line, "slot_width=", actions->slot_width, sizeof(actions->slot_width));
        CodexExtractActionValue(line, "slot_length=", actions->slot_length, sizeof(actions->slot_length));
        CodexExtractActionValue(line, "placement=", actions->slot_placement, sizeof(actions->slot_placement));
    }
    else if (strcmp(action, "create_secondary_slot_cut") == 0)
    {
        CodexExtractActionValue(line, "slot_width=", actions->slot2_width, sizeof(actions->slot2_width));
        CodexExtractActionValue(line, "slot_length=", actions->slot2_length, sizeof(actions->slot2_length));
    }
    else if (strcmp(action, "cut_slot_secondary") == 0)
    {
        CodexExtractActionValue(line, "slot_width=", actions->slot2_width, sizeof(actions->slot2_width));
        CodexExtractActionValue(line, "slot_length=", actions->slot2_length, sizeof(actions->slot2_length));
    }
    else if (strcmp(action, "pattern_hole") == 0)
    {
        CodexExtractActionValue(line, "count=", actions->pattern_count, sizeof(actions->pattern_count));
        CodexExtractActionValue(line, "spacing=", actions->pattern_spacing, sizeof(actions->pattern_spacing));
        CodexExtractActionValue(line, "diameter=", actions->hole_diameter, sizeof(actions->hole_diameter));
    }
    else if (strcmp(action, "round_edge") == 0)
    {
        CodexExtractActionValue(line, "radius=", actions->round_radius, sizeof(actions->round_radius));
    }
    else if (strcmp(action, "create_primary_round") == 0)
    {
        CodexExtractActionValue(line, "radius=", actions->round_radius, sizeof(actions->round_radius));
    }
    else if (strcmp(action, "create_secondary_round") == 0)
    {
        CodexExtractActionValue(line, "radius=", actions->round2_radius, sizeof(actions->round2_radius));
    }
    else if (strcmp(action, "round_edge_secondary") == 0)
    {
        CodexExtractActionValue(line, "radius=", actions->round2_radius, sizeof(actions->round2_radius));
    }
    else if (strcmp(action, "chamfer_edge") == 0)
    {
        CodexExtractActionValue(line, "size=", actions->chamfer_size, sizeof(actions->chamfer_size));
    }
    else if (strcmp(action, "set_reference_strategy") == 0)
    {
        CodexExtractActionValue(line, "mode=", actions->reference_strategy, sizeof(actions->reference_strategy));
    }
    else if (strcmp(action, "save_model") == 0)
    {
        CodexExtractActionValue(line, "suggestedName=", actions->save_name, sizeof(actions->save_name));
    }
    else if (strcmp(action, "save_current_model") == 0)
    {
        CodexExtractActionValue(line, "suggestedName=", actions->save_name, sizeof(actions->save_name));
    }
}

static int CodexLoadQueuedActions(FILE *file, CodexQueuedActions *actions)
{
    char line[512];

    if (file == NULL || actions == NULL)
    {
        return 0;
    }

    CodexQueuedActionsInit(actions);
    while (fgets(line, sizeof(line), file) != NULL)
    {
        CodexQueuedActionsConsumeLine(actions, line);
    }

    return 1;
}

static int CodexExtractActionNameFromLine(const char *line, char *action, size_t action_size)
{
    if (action == NULL || action_size == 0)
    {
        return 0;
    }

    action[0] = '\0';
    if (line == NULL)
    {
        return 0;
    }

    return CodexExtractActionValue(line, "action=", action, action_size);
}

static int CodexIsSequentialPackagedAction(const char *action)
{
    if (action == NULL || action[0] == '\0')
    {
        return 0;
    }

    return
        strcmp(action, "create_plane_sketch_extrude") == 0 ||
        strcmp(action, "create_plane_sketch_extrude_json") == 0 ||
        strcmp(action, "create_plane_sketch_extrude_cut") == 0 ||
        strcmp(action, "create_plane_sketch_extrude_cut_json") == 0 ||
        strcmp(action, "create_datum_plane") == 0 ||
        strcmp(action, "create_origin_datum_plane") == 0 ||
        strcmp(action, "create_plane_offset_datum_plane") == 0 ||
        strcmp(action, "create_two_offset_planes") == 0 ||
        strcmp(action, "save_current_model") == 0 ||
        strcmp(action, "save_model") == 0 ||
        strcmp(action, "analyze_current_solid") == 0;
}

static int CodexQueuedLinesAreSequentialCompatible(char lines[][512], int line_count)
{
    int i;

    if (lines == NULL || line_count <= 0)
    {
        return 0;
    }

    for (i = 0; i < line_count; ++i)
    {
        char action[64];
        if (!CodexExtractActionNameFromLine(lines[i], action, sizeof(action)))
        {
            continue;
        }
        if (!CodexIsSequentialPackagedAction(action))
        {
            return 0;
        }
    }

    return 1;
}

static ProError CodexExecuteSequentialPackagedAction(
    ProMdl current_model,
    ProSolid solid,
    const CodexQueuedActions *actions,
    int action_instance_id,
    char *summary,
    size_t summary_size)
{
    ProError custom_plane_status = PRO_TK_E_NOT_FOUND;

    if (CodexActionHasValue(actions->analyze_current_solid))
    {
        CodexSolidGeoReport geo_report;
        ProError analysis_status;

        CodexResetAnalysisState(&geo_report);
        CodexAppendDebugFile("stage=before_solid_analysis");
        analysis_status = CodexAnalyzeCurrentSolid(solid, "", &geo_report);
        CodexAppendDebugFile("stage=after_solid_analysis");
        if (analysis_status == PRO_TK_NO_ERROR)
        {
            char fragment[192];
            snprintf(
                fragment,
                sizeof(fragment),
                "; solid analyzed (planes=%d, largest_plane=%d, global_edges=%d)",
                geo_report.planar_surface_count,
                geo_report.largest_plane_found,
                geo_report.projection_global_edge_pool_count);
            CodexAppendText(summary, summary_size, fragment);
            return PRO_TK_NO_ERROR;
        }
        CodexAppendText(summary, summary_size, "; solid analysis failed");
        return analysis_status;
    }

    if (CodexActionHasValue(actions->extrude_profile_json_file))
    {
        const char *place_ref_src = CodexActionHasValue(actions->extrude_reference) ? actions->extrude_reference : "FRONT";
        const char *orient_ref_src = CodexActionHasValue(actions->extrude_orient_reference) ? actions->extrude_orient_reference : "TOP";
        double place_offset = CodexActionHasValue(actions->extrude_offset) ? CodexActionToDouble(actions->extrude_offset) : 6.0;
        double orient_offset = CodexActionHasValue(actions->extrude_orient_offset) ? CodexActionToDouble(actions->extrude_orient_offset) : 10.0;
        double height = CodexActionHasValue(actions->extrude_height) ? CodexActionToDouble(actions->extrude_height) : 20.0;
        wchar_t unique_place_plane_name[64];
        wchar_t place_ref_w[64];
        wchar_t orient_ref_w[64];
        char create_place_log[512] = "";
        char extrude_log[768] = "";
        ProErrorlist local_errors;

        memset(place_ref_w, 0, sizeof(place_ref_w));
        memset(orient_ref_w, 0, sizeof(orient_ref_w));
        CodexFormatUniqueFeatureName(L"CDEX_EXTRUDE_PLACE", action_instance_id, unique_place_plane_name, sizeof(unique_place_plane_name) / sizeof(unique_place_plane_name[0]));
        memset(&local_errors, 0, sizeof(local_errors));
        CodexClearLoadedProfileJson();

        CodexAppendDebugFile("stage=before_plane_plus_profile_json_extrude_create");
        custom_plane_status = CodexLoadProfileJsonFromFile(
            actions->extrude_profile_json_file,
            extrude_log,
            sizeof(extrude_log));
        if (custom_plane_status == PRO_TK_NO_ERROR &&
            MultiByteToWideChar(CP_UTF8, 0, place_ref_src, -1, place_ref_w, (int)(sizeof(place_ref_w) / sizeof(place_ref_w[0]))) <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
        }
        else if (custom_plane_status == PRO_TK_NO_ERROR &&
            MultiByteToWideChar(CP_UTF8, 0, orient_ref_src, -1, orient_ref_w, (int)(sizeof(orient_ref_w) / sizeof(orient_ref_w[0]))) <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
        }
        else if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            custom_plane_status = CodexCreateDatumPlaneFromNamedReference(
                solid,
                place_ref_w,
                place_offset,
                unique_place_plane_name,
                create_place_log,
                sizeof(create_place_log));
            if (custom_plane_status == PRO_TK_NO_ERROR)
            {
                custom_plane_status = CodexCreateProfileJsonSketchCurveOnNamedPlanes(
                    solid,
                    height,
                    unique_place_plane_name,
                    orient_ref_w,
                    &local_errors,
                    extrude_log,
                    sizeof(extrude_log));
            }
        }
        CodexAppendDebugFile("stage=after_plane_plus_profile_json_extrude_create");
        if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            char fragment[320];
            snprintf(
                fragment,
                sizeof(fragment),
                "; plane+profile_json extrude succeeded file=%s ref=%s place=%.3f orient_ref=%s orient_offset=%.3f height=%.3f",
                actions->extrude_profile_json_file,
                place_ref_src,
                place_offset,
                orient_ref_src,
                orient_offset,
                height);
            CodexAppendText(summary, summary_size, fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, summary_size, "plane plus profile_json extrude", custom_plane_status, &local_errors, extrude_log[0] != '\0' ? extrude_log : create_place_log);
        }
        CodexClearLoadedProfileJson();
        return custom_plane_status;
    }

    if (CodexActionHasValue(actions->extrude_reference) || CodexActionHasValue(actions->plane_block_reference))
    {
        const char *extrude_profile = CodexActionHasValue(actions->extrude_profile) ? actions->extrude_profile : "rectangle";
        const char *place_ref_src = CodexActionHasValue(actions->extrude_reference) ? actions->extrude_reference : actions->plane_block_reference;
        const char *orient_ref_src = CodexActionHasValue(actions->extrude_orient_reference) ? actions->extrude_orient_reference : (CodexActionHasValue(actions->plane_block_orient_reference) ? actions->plane_block_orient_reference : "TOP");
        double place_offset = CodexActionHasValue(actions->extrude_offset) ? CodexActionToDouble(actions->extrude_offset) : (CodexActionHasValue(actions->plane_block_offset) ? CodexActionToDouble(actions->plane_block_offset) : 6.0);
        double orient_offset = CodexActionHasValue(actions->extrude_orient_offset) ? CodexActionToDouble(actions->extrude_orient_offset) : (CodexActionHasValue(actions->plane_block_orient_offset) ? CodexActionToDouble(actions->plane_block_orient_offset) : 10.0);
        double length = CodexActionHasValue(actions->extrude_length) ? CodexActionToDouble(actions->extrude_length) : (CodexActionHasValue(actions->plane_block_length) ? CodexActionToDouble(actions->plane_block_length) : 80.0);
        double width = CodexActionHasValue(actions->extrude_width) ? CodexActionToDouble(actions->extrude_width) : (CodexActionHasValue(actions->plane_block_width) ? CodexActionToDouble(actions->plane_block_width) : 50.0);
        double height = CodexActionHasValue(actions->extrude_height) ? CodexActionToDouble(actions->extrude_height) : (CodexActionHasValue(actions->plane_block_height) ? CodexActionToDouble(actions->plane_block_height) : 20.0);
        wchar_t unique_place_plane_name[64];
        wchar_t place_ref_w[64];
        wchar_t orient_ref_w[64];
        char create_place_log[512] = "";
        char extrude_log[768] = "";
        ProErrorlist local_errors;

        memset(place_ref_w, 0, sizeof(place_ref_w));
        memset(orient_ref_w, 0, sizeof(orient_ref_w));
        CodexFormatUniqueFeatureName(L"CDEX_EXTRUDE_PLACE", action_instance_id, unique_place_plane_name, sizeof(unique_place_plane_name) / sizeof(unique_place_plane_name[0]));
        memset(&local_errors, 0, sizeof(local_errors));

        CodexAppendDebugFile("stage=before_plane_plus_extrude_create");
        if (_stricmp(extrude_profile, "rectangle") != 0)
        {
            custom_plane_status = PRO_TK_UNSUPPORTED;
            snprintf(extrude_log, sizeof(extrude_log), "; unsupported extrude profile=%s; current packaged interface supports rectangle only", extrude_profile);
        }
        else if (MultiByteToWideChar(CP_UTF8, 0, place_ref_src, -1, place_ref_w, (int)(sizeof(place_ref_w) / sizeof(place_ref_w[0]))) <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
        }
        else if (MultiByteToWideChar(CP_UTF8, 0, orient_ref_src, -1, orient_ref_w, (int)(sizeof(orient_ref_w) / sizeof(orient_ref_w[0]))) <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
        }
        else
        {
            custom_plane_status = CodexCreateDatumPlaneFromNamedReference(
                solid,
                place_ref_w,
                place_offset,
                unique_place_plane_name,
                create_place_log,
                sizeof(create_place_log));
            if (custom_plane_status == PRO_TK_NO_ERROR)
            {
                custom_plane_status = CodexCreateRectangleSketchProtrusionOnNamedPlanes(
                    solid,
                    length,
                    width,
                    height,
                    unique_place_plane_name,
                    place_ref_w,
                    orient_ref_w,
                    &local_errors,
                    extrude_log,
                    sizeof(extrude_log));
            }
        }
        CodexAppendDebugFile("stage=after_plane_plus_extrude_create");
        if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            char fragment[256];
            snprintf(
                fragment,
                sizeof(fragment),
                "; plane+extrude succeeded profile=%s ref=%s place=%.3f orient_ref=%s orient_offset=%.3f size=%.3fx%.3fx%.3f",
                extrude_profile,
                place_ref_src,
                place_offset,
                orient_ref_src,
                orient_offset,
                length,
                width,
                height);
            CodexAppendText(summary, summary_size, fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, summary_size, "plane plus extrude", custom_plane_status, &local_errors, extrude_log[0] != '\0' ? extrude_log : create_place_log);
        }
        return custom_plane_status;
    }

    if (actions->cut_action_count > 0)
    {
        int i;
        ProError overall_status = PRO_TK_NO_ERROR;
        for (i = 0; i < actions->cut_action_count; ++i)
        {
            const char *cut_profile = CodexActionHasValue(actions->cut_actions[i].profile) ? actions->cut_actions[i].profile : "rectangle";
            const char *place_ref_src = actions->cut_actions[i].reference;
            const char *orient_ref_src = CodexActionHasValue(actions->cut_actions[i].orient_reference) ? actions->cut_actions[i].orient_reference : "TOP";
            double place_offset = CodexActionHasValue(actions->cut_actions[i].offset) ? CodexActionToDouble(actions->cut_actions[i].offset) : 6.0;
            double orient_offset = CodexActionHasValue(actions->cut_actions[i].orient_offset) ? CodexActionToDouble(actions->cut_actions[i].orient_offset) : 10.0;
            double length = CodexActionHasValue(actions->cut_actions[i].length) ? CodexActionToDouble(actions->cut_actions[i].length) : 40.0;
            double width = CodexActionHasValue(actions->cut_actions[i].width) ? CodexActionToDouble(actions->cut_actions[i].width) : 20.0;
            double height = CodexActionHasValue(actions->cut_actions[i].height) ? CodexActionToDouble(actions->cut_actions[i].height) : 10.0;
            int cut_std_direction;
            int cut_material_side;
            wchar_t unique_cut_plane_name[64];
            wchar_t place_ref_w[64];
            wchar_t orient_ref_w[64];
            char cut_place_log[512] = "";
            char cut_log[768] = "";
            ProErrorlist cut_errors;
            ProError line_status;
            char stage_line[96];

            memset(place_ref_w, 0, sizeof(place_ref_w));
            memset(orient_ref_w, 0, sizeof(orient_ref_w));
            CodexChooseDefaultCutSide(place_ref_src, place_offset, &cut_std_direction, &cut_material_side);
            cut_std_direction = CodexParseCutDirectionValue(actions->cut_actions[i].direction, cut_std_direction);
            cut_material_side = CodexParseCutMaterialSideValue(actions->cut_actions[i].material_side, cut_material_side);
            CodexFormatUniqueFeatureName(L"CDEX_CUT_PLACE", action_instance_id * 100 + (i + 1), unique_cut_plane_name, sizeof(unique_cut_plane_name) / sizeof(unique_cut_plane_name[0]));
            memset(&cut_errors, 0, sizeof(cut_errors));

            snprintf(stage_line, sizeof(stage_line), "stage=before_plane_plus_extrude_cut_create_%d", i + 1);
            CodexAppendDebugFile(stage_line);
            if (_stricmp(cut_profile, "rectangle") != 0 && _stricmp(cut_profile, "profile_json") != 0)
            {
                line_status = PRO_TK_UNSUPPORTED;
                snprintf(cut_log, sizeof(cut_log), "; unsupported cut profile=%s; current packaged interface supports rectangle/profile_json only", cut_profile);
            }
            else if (MultiByteToWideChar(CP_UTF8, 0, place_ref_src, -1, place_ref_w, (int)(sizeof(place_ref_w) / sizeof(place_ref_w[0]))) <= 0)
            {
                line_status = PRO_TK_BAD_INPUTS;
            }
            else if (MultiByteToWideChar(CP_UTF8, 0, orient_ref_src, -1, orient_ref_w, (int)(sizeof(orient_ref_w) / sizeof(orient_ref_w[0]))) <= 0)
            {
                line_status = PRO_TK_BAD_INPUTS;
            }
            else
            {
                line_status = CodexCreateDatumPlaneFromNamedReference(
                    solid,
                    place_ref_w,
                    place_offset,
                    unique_cut_plane_name,
                    cut_place_log,
                    sizeof(cut_place_log));
                if (line_status == PRO_TK_NO_ERROR)
                {
                    if (_stricmp(cut_profile, "profile_json") == 0)
                    {
                        line_status = CodexLoadProfileJsonFromFile(
                            actions->cut_actions[i].profile_json_file,
                            cut_log,
                            sizeof(cut_log));
                        if (line_status == PRO_TK_NO_ERROR)
                        {
                            line_status = CodexCreateProfileJsonSketchCutOnNamedPlanes(
                                solid,
                                height,
                                unique_cut_plane_name,
                                place_ref_w,
                                orient_ref_w,
                                cut_std_direction,
                                cut_material_side,
                                &cut_errors,
                                cut_log,
                                sizeof(cut_log));
                        }
                        CodexClearLoadedProfileJson();
                    }
                    else
                    {
                        line_status = CodexCreateRectangleSketchCutOnNamedPlanes(
                            solid,
                            length,
                            width,
                            height,
                            unique_cut_plane_name,
                            place_ref_w,
                            orient_ref_w,
                            cut_std_direction,
                            cut_material_side,
                            &cut_errors,
                            cut_log,
                            sizeof(cut_log));
                    }
                }
            }
            snprintf(stage_line, sizeof(stage_line), "stage=after_plane_plus_extrude_cut_create_%d", i + 1);
            CodexAppendDebugFile(stage_line);

            if (line_status == PRO_TK_NO_ERROR)
            {
                char fragment[320];
                snprintf(
                    fragment,
                    sizeof(fragment),
                    "; cut[%d] succeeded profile=%s ref=%s place=%.3f orient_ref=%s orient_offset=%.3f size=%.3fx%.3fx%.3f",
                    i + 1,
                    cut_profile,
                    place_ref_src,
                    place_offset,
                    orient_ref_src,
                    orient_offset,
                    length,
                    width,
                    height);
                CodexAppendText(summary, summary_size, fragment);
            }
            else
            {
                CodexAppendFeatureFailureSummary(summary, summary_size, "plane plus extrude cut", line_status, &cut_errors, cut_log[0] != '\0' ? cut_log : cut_place_log);
                overall_status = line_status;
            }
        }
        return overall_status;
    }

    if (CodexActionHasValue(actions->datum_plane_reference))
    {
        double offset_value = CodexActionHasValue(actions->datum_plane_offset) ? CodexActionToDouble(actions->datum_plane_offset) : 5.0;
        int use_origin_mode = CodexActionHasValue(actions->datum_plane_mode) && _stricmp(actions->datum_plane_mode, "origin") == 0;
        wchar_t reference_name_w[64];
        char custom_plane_debug[768] = "";
        ProSelection csys_sel = NULL;
        int wide_len = 0;
        int axis_type = PRO_DTMPLN_OFF_CSYS_X;

        CodexAppendDebugFile("stage=before_named_datum_plane_create");
        memset(reference_name_w, 0, sizeof(reference_name_w));
        wide_len = MultiByteToWideChar(CP_UTF8, 0, actions->datum_plane_reference, -1, reference_name_w, (int)(sizeof(reference_name_w) / sizeof(reference_name_w[0])));
        if (wide_len <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
        }
        else if (use_origin_mode)
        {
            custom_plane_status = CodexMapNamedDatumReferenceToCsysAxis(
                actions->datum_plane_reference,
                &axis_type,
                custom_plane_debug,
                sizeof(custom_plane_debug));
            if (custom_plane_status == PRO_TK_NO_ERROR)
            {
                custom_plane_status = CodexFindNamedCsysSelection(solid, L"PRT_CSYS_DEF", &csys_sel);
            }
            if (custom_plane_status != PRO_TK_NO_ERROR || csys_sel == NULL)
            {
                if (custom_plane_status == PRO_TK_NO_ERROR)
                {
                    custom_plane_status = PRO_TK_E_NOT_FOUND;
                }
            }
            else
            {
                custom_plane_status = CodexCreateCsysOffsetDatumPlane(
                    solid,
                    csys_sel,
                    axis_type,
                    offset_value,
                    custom_plane_debug,
                    sizeof(custom_plane_debug));
            }
        }
        else
        {
            custom_plane_status = CodexCreateDatumPlaneFromNamedReference(
                solid,
                reference_name_w,
                offset_value,
                NULL,
                custom_plane_debug,
                sizeof(custom_plane_debug));
        }
        CodexAppendDebugFile("stage=after_named_datum_plane_create");
        if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            char fragment[256];
            snprintf(
                fragment,
                sizeof(fragment),
                "; datum plane created from %s offset %.3f (%s)",
                actions->datum_plane_reference,
                offset_value,
                use_origin_mode ? "origin-csys" : "plane-normal");
            CodexAppendText(summary, summary_size, fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, summary_size, "named datum plane", custom_plane_status, NULL, custom_plane_debug);
        }
        if (csys_sel != NULL) ProSelectionFree(&csys_sel);
        return custom_plane_status;
    }

    if (CodexActionHasValue(actions->datum_plane_chain_reference))
    {
        double offset1 = CodexActionHasValue(actions->datum_plane_chain_offset1) ? CodexActionToDouble(actions->datum_plane_chain_offset1) : 6.0;
        double offset2 = CodexActionHasValue(actions->datum_plane_chain_offset2) ? CodexActionToDouble(actions->datum_plane_chain_offset2) : 4.0;
        wchar_t reference_name_w[64];
        char custom_plane_debug[768] = "";
        int wide_len = 0;

        CodexAppendDebugFile("stage=before_chained_datum_plane_create");
        memset(reference_name_w, 0, sizeof(reference_name_w));
        wide_len = MultiByteToWideChar(CP_UTF8, 0, actions->datum_plane_chain_reference, -1, reference_name_w, (int)(sizeof(reference_name_w) / sizeof(reference_name_w[0])));
        if (wide_len <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
        }
        else
        {
            custom_plane_status = CodexCreateChainedOffsetDatumPlanes(
                solid,
                reference_name_w,
                offset1,
                offset2,
                custom_plane_debug,
                sizeof(custom_plane_debug));
        }
        CodexAppendDebugFile("stage=after_chained_datum_plane_create");
        if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            char fragment[256];
            snprintf(
                fragment,
                sizeof(fragment),
                "; chained datum planes created from %s offsets %.3f -> %.3f",
                actions->datum_plane_chain_reference,
                offset1,
                offset2);
            CodexAppendText(summary, summary_size, fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, summary_size, "chained datum planes", custom_plane_status, NULL, custom_plane_debug);
        }
        return custom_plane_status;
    }

    if (CodexActionHasValue(actions->save_name))
    {
        ProError save_status;
        CodexAppendDebugFile("stage=model_save_begin");
        save_status = ProMdlSave(current_model);
        {
            char save_line[96];
            snprintf(save_line, sizeof(save_line), "stage=model_save_done; status=%d(%s)", save_status, CodexErrorLabel(save_status));
            CodexAppendDebugFile(save_line);
        }
        if (save_status == PRO_TK_NO_ERROR)
        {
            char fragment[192];
            snprintf(fragment, sizeof(fragment), "; save requested%s%s", CodexActionHasValue(actions->save_name) ? " name=" : "", CodexActionHasValue(actions->save_name) ? actions->save_name : "");
            CodexAppendText(summary, summary_size, fragment);
        }
        else
        {
            char fragment[64];
            snprintf(fragment, sizeof(fragment), "; save failed(%d)", save_status);
            CodexAppendText(summary, summary_size, fragment);
        }
        return save_status;
    }

    CodexAppendText(summary, summary_size, "; sequential action skipped(no supported packaged action)");
    return PRO_TK_E_NOT_FOUND;
}

static int CodexActionHasValue(const char *value)
{
    return value != NULL && value[0] != '\0';
}

static double CodexActionToDouble(const char *value)
{
    return CodexActionHasValue(value) ? atof(value) : 0.0;
}

static int CodexActionToInt(const char *value)
{
    return CodexActionHasValue(value) ? atoi(value) : 0;
}

static void CodexAppendFeatureFailureSummary(
    char *summary,
    size_t summary_size,
    const char *prefix,
    ProError status,
    const ProErrorlist *errors,
    const char *debug_text)
{
    char fragment[128];

    if (summary == NULL || summary_size == 0 || prefix == NULL)
    {
        return;
    }

    snprintf(fragment, sizeof(fragment), "; %s failed(%d)", prefix, status);
    CodexAppendText(summary, summary_size, fragment);
    if (errors != NULL)
    {
        CodexAppendFeatureErrors(summary, summary_size, errors);
    }
    if (debug_text != NULL && debug_text[0] != '\0')
    {
        CodexAppendText(summary, summary_size, debug_text);
    }
}

typedef struct CodexFeatureHandoff
{
    ProSolid solid;
    double primary_a;
    double primary_b;
    double primary_h;
    int route_variant;
    const char *family_id;
    const char *next_capability;
} CodexFeatureHandoff;

static void CodexFeatureHandoffInit(CodexFeatureHandoff *handoff)
{
    if (handoff == NULL)
    {
        return;
    }

    memset(handoff, 0, sizeof(*handoff));
}

static ProError CodexPrepareBracketHandoff(
    ProSolid solid,
    const CodexQueuedActions *actions,
    CodexFeatureHandoff *handoff)
{
    if (actions == NULL || handoff == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    CodexFeatureHandoffInit(handoff);
    handoff->solid = solid;
    handoff->primary_a = CodexActionToDouble(actions->bracket_length);
    handoff->primary_b = CodexActionToDouble(actions->bracket_width);
    handoff->primary_h = CodexActionToDouble(actions->bracket_height);
    handoff->route_variant = CodexActionToInt(actions->bracket_ribs);
    handoff->family_id = "bracket";

    if (handoff->route_variant == 3)
    {
        handoff->next_capability = "second_staged_sketch";
    }
    else if (handoff->route_variant == 2)
    {
        handoff->next_capability = "second_placeholder";
    }
    else if (handoff->route_variant > 0)
    {
        handoff->next_capability = "bracket_rib";
    }

    if (handoff->route_variant <= 0)
    {
        return PRO_TK_E_NOT_FOUND;
    }

    return PRO_TK_NO_ERROR;
}

static ProError CodexDispatchFollowupCapability(
    const CodexFeatureHandoff *handoff,
    ProErrorlist *rib_errors,
    char *rib_debug,
    size_t rib_debug_size)
{
    ProError rib_status = PRO_TK_E_NOT_FOUND;

    if (handoff == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    if (handoff->route_variant == 3)
    {
        CodexAppendDebugFile("stage=before_second_staged_sketch_creation");
        rib_status = CodexCreateBracketSecondFeatureStagedSketch(
            handoff->solid,
            handoff->primary_a,
            handoff->primary_b,
            handoff->primary_h,
            rib_errors,
            rib_debug,
            rib_debug_size);
        CodexAppendDebugFile("stage=after_second_staged_sketch_creation");
    }
    else if (handoff->route_variant == 2)
    {
        CodexAppendDebugFile("stage=skip_second_placeholder_creation");
        CodexAppendDebugFile("second_placeholder_route=disabled_known_crash_path");
        rib_status = PRO_TK_UNSUPPORTED;
        if (rib_debug != NULL && rib_debug_size > 0)
        {
            snprintf(
                rib_debug,
                rib_debug_size,
                "; second placeholder disabled: direct non-first-feature create is a known crash path");
        }
    }
    else
    {
        CodexAppendDebugFile("stage=before_bracket_rib_creation");
        rib_status = CodexCreateBracketRibFeature(
            handoff->solid,
            handoff->primary_a,
            handoff->primary_b,
            handoff->primary_h,
            rib_errors,
            rib_debug,
            rib_debug_size);
        CodexAppendDebugFile("stage=after_bracket_rib_creation");
        {
            char rib_dispatch_line[96];
            snprintf(
                rib_dispatch_line,
                sizeof(rib_dispatch_line),
                "stage=rib_after_feature_dispatch; status=%d(%s)",
                rib_status,
                CodexErrorLabel(rib_status));
            CodexAppendDebugFile(rib_dispatch_line);
        }
    }

    return rib_status;
}

static ProError CodexRunBracketFollowupFeature(
    ProSolid solid,
    const CodexQueuedActions *actions,
    ProErrorlist *rib_errors,
    char *rib_debug,
    size_t rib_debug_size)
{
    CodexFeatureHandoff handoff;
    ProError status;

    status = CodexPrepareBracketHandoff(solid, actions, &handoff);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    return CodexDispatchFollowupCapability(&handoff, rib_errors, rib_debug, rib_debug_size);
}

static void CodexAppendBracketFollowupSummary(
    char *summary,
    size_t summary_size,
    int ribs,
    ProError rib_status,
    const ProErrorlist *rib_errors,
    const char *rib_debug)
{
    if (summary == NULL || summary_size == 0 || ribs <= 0)
    {
        return;
    }

    if (ribs == 3)
    {
        if (rib_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, summary_size, "; second staged sketch context created");
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, summary_size, "second staged sketch", rib_status, rib_errors, rib_debug);
        }
    }
    else if (ribs == 2)
    {
        if (rib_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, summary_size, "; second placeholder feature created");
        }
        else if (rib_status == PRO_TK_UNSUPPORTED)
        {
            CodexAppendText(summary, summary_size, "; second placeholder disabled");
            if (rib_debug != NULL && rib_debug[0] != '\0')
            {
                CodexAppendText(summary, summary_size, rib_debug);
            }
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, summary_size, "second placeholder", rib_status, rib_errors, rib_debug);
        }
    }
    else if (rib_status == PRO_TK_NO_ERROR)
    {
        CodexAppendText(summary, summary_size, "; bracket ribs created");
    }
    else if (rib_status == PRO_TK_UNSUPPORTED && rib_debug != NULL && strstr(rib_debug, "rib_create_skipped_for_safety") != NULL)
    {
        CodexAppendText(summary, summary_size, "; bracket ribs skipped for safety");
        CodexAppendText(summary, summary_size, rib_debug);
    }
    else
    {
        CodexAppendFeatureFailureSummary(summary, summary_size, "bracket ribs", rib_status, rib_errors, rib_debug);
    }
}

static int CodexExecutePendingJobCommand(uiCmdCmdId command, uiCmdValue *p_value, void *p_push_command_data)
{
    FILE *file = fopen(CODEX_ACTIONS_FILE, "r");
    CodexQueuedActions actions;
    char queued_lines[128][512];
    int queued_line_count = 0;
    char active_part_name[128] = "";
    char summary[512] = "";
    char debug_report[2048] = "";
    ProSolid solid;
    ProError status;
    ProError block_status = PRO_TK_E_NOT_FOUND;
    ProError phone_status = PRO_TK_E_NOT_FOUND;
    ProError rib_status = PRO_TK_E_NOT_FOUND;
    ProError hole_status = PRO_TK_E_NOT_FOUND;
    ProError slot_status = PRO_TK_E_NOT_FOUND;
    ProError analysis_status = PRO_TK_E_NOT_FOUND;
    ProError round_status = PRO_TK_E_NOT_FOUND;
    ProError save_status = PRO_TK_E_NOT_FOUND;
    ProError custom_plane_status = PRO_TK_E_NOT_FOUND;
    ProErrorlist block_errors;
    ProErrorlist phone_errors;
    ProErrorlist rib_errors;
    ProErrorlist hole_errors;
    ProErrorlist slot_errors;
    ProErrorlist round_errors;
    CodexSolidGeoReport geo_report;
    CodexExecutionMode exec_mode;
    ProMdl current_model;
    ProName current_model_name;
    ProMdlType current_model_type = PRO_MDL_UNUSED;
    wchar_t message[PRO_LINE_SIZE];
    char block_debug[768] = "";
    char phone_debug[768] = "";
    char rib_debug[768] = "";
    char hole_debug[768] = "";
    char slot_debug[768] = "";
    char round_debug[768] = "";
    char custom_plane_debug[768] = "";
    char followup_cut_debug[768] = "";
    ProSelection custom_place_plane_sel = NULL;
    ProSelection custom_orient_plane_sel = NULL;
    ProSelection custom_aux_plane_sel = NULL;
    ProSelection preflight_seed_place = NULL;
    ProSelection preflight_seed_orient = NULL;
    ProSelection preflight_seed_aux = NULL;

    memset(&block_errors, 0, sizeof(block_errors));
    memset(&phone_errors, 0, sizeof(phone_errors));
    memset(&rib_errors, 0, sizeof(rib_errors));
    memset(&hole_errors, 0, sizeof(hole_errors));
    memset(&slot_errors, 0, sizeof(slot_errors));
    memset(&round_errors, 0, sizeof(round_errors));
    CodexResetAnalysisState(&geo_report);
    CodexQueuedActionsInit(&actions);
    CodexResetDebugFile("mode=execute_pending_job");

    if (file == NULL)
    {
        CodexWriteDebugFile("No pending action list found.");
        CodexShowMessage(L"No pending action list found.");
        CodexAppendDebugFile("stage=execute_pending_job_return");
        return 0;
    }

    while (queued_line_count < (int)(sizeof(queued_lines) / sizeof(queued_lines[0])) &&
           fgets(queued_lines[queued_line_count], sizeof(queued_lines[queued_line_count]), file) != NULL)
    {
        if (queued_lines[queued_line_count][0] == '\0' ||
            queued_lines[queued_line_count][0] == '\n' ||
            queued_lines[queued_line_count][0] == '\r')
        {
            continue;
        }
        ++queued_line_count;
    }

    fclose(file);

    CodexQueuedActionsInit(&actions);
    {
        int queued_index;
        for (queued_index = 0; queued_index < queued_line_count; ++queued_index)
        {
            CodexQueuedActionsConsumeLine(&actions, queued_lines[queued_index]);
        }
    }

    summary[0] = '\0';
    exec_mode = CodexDetermineExecutionMode(&actions);
    if (exec_mode == CODEX_EXEC_MODE_ANALYZE_ONLY)
    {
        CodexAppendDebugFile("execution_mode=analyze_only");
    }
    else if (exec_mode == CODEX_EXEC_MODE_ANALYZE_THEN_BUILD)
    {
        CodexAppendDebugFile("execution_mode=analyze_then_build");
    }
    else
    {
        CodexAppendDebugFile("execution_mode=build_only");
    }

    status = ProMdlCurrentGet(&current_model);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexWriteDebugFile("No active model. Please open or create a part first.");
        CodexShowMessage(L"No active model. Please open or create a part first.");
        CodexAppendDebugFile("stage=execute_pending_job_return");
        return 0;
    }

    status = ProMdlTypeGet(current_model, &current_model_type);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexWriteDebugFile("Failed to read current model type.");
        CodexShowMessage(L"Failed to read current model type.");
        CodexAppendDebugFile("stage=execute_pending_job_return");
        return 0;
    }

    if (current_model_type != PRO_MDL_PART)
    {
        swprintf(
            message,
            PRO_LINE_SIZE,
            L"Current model is %ls. Please activate a PART first.",
            CodexModelTypeLabel(current_model_type));
        CodexShowMessage(message);
        {
            char debug_line[256];
            snprintf(debug_line, sizeof(debug_line), "Current model is not PART: %ls", CodexModelTypeLabel(current_model_type));
            CodexWriteDebugFile(debug_line);
        }
        CodexAppendDebugFile("stage=execute_pending_job_return");
        return 0;
    }

    status = ProMdlNameGet(current_model, current_model_name);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexWriteDebugFile("Current part found, but name lookup failed.");
        CodexShowMessage(L"Current part found, but name lookup failed.");
        CodexAppendDebugFile("stage=execute_pending_job_return");
        return 0;
    }

    ProWstringToString(active_part_name, current_model_name);
    solid = (ProSolid)current_model;

    if (queued_line_count > 1 && CodexQueuedLinesAreSequentialCompatible(queued_lines, queued_line_count))
    {
        int queued_index;
        char sequential_summary[2048] = "";
        wchar_t sequential_message[PRO_LINE_SIZE];
        sequential_summary[0] = '\0';

        for (queued_index = 0; queued_index < queued_line_count; ++queued_index)
        {
            CodexQueuedActions line_actions;
            char action_name[64] = "";
            char line_debug[640] = "";

            CodexQueuedActionsInit(&line_actions);
            CodexQueuedActionsConsumeLine(&line_actions, queued_lines[queued_index]);
            CodexExtractActionNameFromLine(queued_lines[queued_index], action_name, sizeof(action_name));
            snprintf(line_debug, sizeof(line_debug), "sequential_action[%d]=%s", queued_index + 1, action_name[0] != '\0' ? action_name : "(unknown)");
            CodexAppendDebugFile(line_debug);
            CodexExecuteSequentialPackagedAction(current_model, solid, &line_actions, queued_index + 1, sequential_summary, sizeof(sequential_summary));
        }

        if (sequential_summary[0] == '\0')
        {
            strncpy(sequential_summary, "sequential queue finished; no packaged actions executed", sizeof(sequential_summary) - 1);
            sequential_summary[sizeof(sequential_summary) - 1] = '\0';
        }

        snprintf(
            debug_report,
            sizeof(debug_report),
            "part=%s\nsummary=%s\nmode=sequential_packaged_queue\nline_count=%d\n",
            active_part_name,
            sequential_summary,
            queued_line_count);
        CodexAppendDebugFile("----summary----");
        CodexAppendDebugFile(debug_report);
        CodexAppendDebugFile("stage=execute_pending_job_return");
        swprintf(sequential_message, PRO_LINE_SIZE, L"%S: %S. Full log: last_run_debug.txt", active_part_name, sequential_summary);
        CodexShowMessage(sequential_message);
        return 0;
    }

    if (CodexActionHasValue(actions.part_name) && _stricmp(actions.part_name, active_part_name) != 0)
    {
        char fragment[192];
        snprintf(
            fragment,
            sizeof(fragment),
            "using active part %s instead of queued %s",
            active_part_name,
            actions.part_name);
        CodexAppendText(summary, sizeof(summary), fragment);
    }
    else
    {
        char fragment[160];
        snprintf(fragment, sizeof(fragment), "using active part %s", active_part_name);
        CodexAppendText(summary, sizeof(summary), fragment);
    }
    {
        char debug_header[256];
        snprintf(
            debug_header,
            sizeof(debug_header),
            "part=%s; requested=%s; analyze=%s; datum_mode=%s; datum_ref=%s; datum_offset=%s; datum_chain_ref=%s; datum_chain_offsets=%s,%s; sketch_profile=%s; sketch_ref=%s; sketch_offsets=%s,%s; sketch_size=%sx%s; extrude_profile=%s; extrude_ref=%s; extrude_offsets=%s,%s; extrude_size=%sx%sx%s; plane_block_ref=%s; plane_block_offsets=%s,%s; plane_block_size=%sx%sx%s; custom_planes=%s; custom_place=%s; custom_orient=%s; custom_aux=%s; bracket=%sx%sx%s;ribs=%s; phone=%sx%sx%s;camera=%sx%sx%s; lshape=%sx%sx%s; block=%sx%sx%s; cylinder=%sx%s; hole=%s; slot=%sx%s",
            active_part_name,
            CodexActionHasValue(actions.part_name) ? actions.part_name : "(none)",
            CodexActionHasValue(actions.analyze_current_solid) ? actions.analyze_current_solid : "0",
            CodexActionHasValue(actions.datum_plane_mode) ? actions.datum_plane_mode : "(none)",
            CodexActionHasValue(actions.datum_plane_reference) ? actions.datum_plane_reference : "(none)",
            CodexActionHasValue(actions.datum_plane_offset) ? actions.datum_plane_offset : "(default:5)",
            CodexActionHasValue(actions.datum_plane_chain_reference) ? actions.datum_plane_chain_reference : "(none)",
            CodexActionHasValue(actions.datum_plane_chain_offset1) ? actions.datum_plane_chain_offset1 : "(default:6)",
            CodexActionHasValue(actions.datum_plane_chain_offset2) ? actions.datum_plane_chain_offset2 : "(default:4)",
            CodexActionHasValue(actions.sketch_profile) ? actions.sketch_profile : "(none)",
            CodexActionHasValue(actions.sketch_reference) ? actions.sketch_reference : "(none)",
            CodexActionHasValue(actions.sketch_offset) ? actions.sketch_offset : "(default:6)",
            CodexActionHasValue(actions.sketch_orient_offset) ? actions.sketch_orient_offset : "(default:10)",
            CodexActionHasValue(actions.sketch_length) ? actions.sketch_length : "(none)",
            CodexActionHasValue(actions.sketch_width) ? actions.sketch_width : "(none)",
            CodexActionHasValue(actions.extrude_profile) ? actions.extrude_profile : "(none)",
            CodexActionHasValue(actions.extrude_reference) ? actions.extrude_reference : "(none)",
            CodexActionHasValue(actions.extrude_offset) ? actions.extrude_offset : "(default:6)",
            CodexActionHasValue(actions.extrude_orient_offset) ? actions.extrude_orient_offset : "(default:10)",
            CodexActionHasValue(actions.extrude_length) ? actions.extrude_length : "(none)",
            CodexActionHasValue(actions.extrude_width) ? actions.extrude_width : "(none)",
            CodexActionHasValue(actions.extrude_height) ? actions.extrude_height : "(none)",
            CodexActionHasValue(actions.plane_block_reference) ? actions.plane_block_reference : "(none)",
            CodexActionHasValue(actions.plane_block_offset) ? actions.plane_block_offset : "(default:6)",
            CodexActionHasValue(actions.plane_block_orient_offset) ? actions.plane_block_orient_offset : "(default:10)",
            CodexActionHasValue(actions.plane_block_length) ? actions.plane_block_length : "(none)",
            CodexActionHasValue(actions.plane_block_width) ? actions.plane_block_width : "(none)",
            CodexActionHasValue(actions.plane_block_height) ? actions.plane_block_height : "(none)",
            CodexActionHasValue(actions.test_custom_planes) ? actions.test_custom_planes : "0",
            CodexActionHasValue(actions.test_custom_plane_place) ? actions.test_custom_plane_place : "0",
            CodexActionHasValue(actions.test_custom_plane_orient) ? actions.test_custom_plane_orient : "0",
            CodexActionHasValue(actions.test_custom_plane_aux) ? actions.test_custom_plane_aux : "0",
            CodexActionHasValue(actions.bracket_length) ? actions.bracket_length : "(none)",
            CodexActionHasValue(actions.bracket_width) ? actions.bracket_width : "(none)",
            CodexActionHasValue(actions.bracket_height) ? actions.bracket_height : "(none)",
            CodexActionHasValue(actions.bracket_ribs) ? actions.bracket_ribs : "0",
            CodexActionHasValue(actions.phone_length) ? actions.phone_length : "(none)",
            CodexActionHasValue(actions.phone_width) ? actions.phone_width : "(none)",
            CodexActionHasValue(actions.phone_thickness) ? actions.phone_thickness : "(none)",
            CodexActionHasValue(actions.phone_camera_length) ? actions.phone_camera_length : "(none)",
            CodexActionHasValue(actions.phone_camera_width) ? actions.phone_camera_width : "(none)",
            CodexActionHasValue(actions.phone_camera_height) ? actions.phone_camera_height : "(none)",
            CodexActionHasValue(actions.l_length) ? actions.l_length : "(none)",
            CodexActionHasValue(actions.l_width) ? actions.l_width : "(none)",
            CodexActionHasValue(actions.l_height) ? actions.l_height : "(none)",
            CodexActionHasValue(actions.block_length) ? actions.block_length : "(none)",
            CodexActionHasValue(actions.block_width) ? actions.block_width : "(none)",
            CodexActionHasValue(actions.block_height) ? actions.block_height : "(none)",
            CodexActionHasValue(actions.cylinder_diameter) ? actions.cylinder_diameter : "(none)",
            CodexActionHasValue(actions.cylinder_height) ? actions.cylinder_height : "(none)",
            CodexActionHasValue(actions.hole_diameter) ? actions.hole_diameter : "(none)",
            CodexActionHasValue(actions.slot_length) ? actions.slot_length : "(none)",
            CodexActionHasValue(actions.slot_width) ? actions.slot_width : "(none)");
        CodexAppendDebugFile(debug_header);
    }

    if (exec_mode == CODEX_EXEC_MODE_ANALYZE_ONLY || exec_mode == CODEX_EXEC_MODE_ANALYZE_THEN_BUILD)
    {
        CodexAppendDebugFile("stage=before_solid_analysis");
        analysis_status = CodexAnalyzeCurrentSolid(solid, active_part_name, &geo_report);
        CodexAppendDebugFile("stage=after_solid_analysis");
        if (analysis_status == PRO_TK_NO_ERROR)
        {
            char fragment[192];
            snprintf(
                fragment,
                sizeof(fragment),
                "; solid analyzed (planes=%d, largest_plane=%d, global_edges=%d)",
                geo_report.planar_surface_count,
                geo_report.largest_plane_found,
                geo_report.projection_global_edge_pool_count);
            CodexAppendText(summary, sizeof(summary), fragment);
        }
        else
        {
            CodexAppendText(summary, sizeof(summary), "; solid analysis failed");
        }
    }

    if (exec_mode == CODEX_EXEC_MODE_ANALYZE_ONLY)
    {
        CodexAppendDebugFile("stage=skip_build_due_to_analyze_only_mode");
    }
    else if (CodexActionHasValue(actions.extrude_profile_json_file))
    {
        const char *place_ref_src = CodexActionHasValue(actions.extrude_reference) ? actions.extrude_reference : "FRONT";
        const char *orient_ref_src = CodexActionHasValue(actions.extrude_orient_reference) ? actions.extrude_orient_reference : "TOP";
        double place_offset = CodexActionHasValue(actions.extrude_offset) ? CodexActionToDouble(actions.extrude_offset) : 6.0;
        double orient_offset = CodexActionHasValue(actions.extrude_orient_offset) ? CodexActionToDouble(actions.extrude_orient_offset) : 10.0;
        double height = CodexActionHasValue(actions.extrude_height) ? CodexActionToDouble(actions.extrude_height) : 20.0;
        wchar_t place_ref_w[64];
        wchar_t orient_ref_w[64];
        char create_place_log[512] = "";
        char create_orient_log[512] = "";
        char extrude_log[768] = "";
        ProErrorlist local_errors;

        memset(place_ref_w, 0, sizeof(place_ref_w));
        memset(orient_ref_w, 0, sizeof(orient_ref_w));
        memset(&local_errors, 0, sizeof(local_errors));
        CodexClearLoadedProfileJson();

        CodexAppendDebugFile("stage=before_plane_plus_profile_json_extrude_create");
        custom_plane_status = CodexLoadProfileJsonFromFile(
            actions.extrude_profile_json_file,
            extrude_log,
            sizeof(extrude_log));
        if (custom_plane_status == PRO_TK_NO_ERROR &&
            MultiByteToWideChar(CP_UTF8, 0, place_ref_src, -1, place_ref_w, (int)(sizeof(place_ref_w) / sizeof(place_ref_w[0]))) <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
            CodexAppendDebugFile("plane_plus_profile_json_place_reference_utf8_to_wide_failed");
        }
        else if (custom_plane_status == PRO_TK_NO_ERROR &&
            MultiByteToWideChar(CP_UTF8, 0, orient_ref_src, -1, orient_ref_w, (int)(sizeof(orient_ref_w) / sizeof(orient_ref_w[0]))) <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
            CodexAppendDebugFile("plane_plus_profile_json_orient_reference_utf8_to_wide_failed");
        }
        else if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            custom_plane_status = CodexCreateDatumPlaneFromNamedReference(
                solid,
                place_ref_w,
                place_offset,
                L"CDEX_EXTRUDE_PLACE",
                create_place_log,
                sizeof(create_place_log));
            if (custom_plane_status == PRO_TK_NO_ERROR)
            {
                block_status = CodexCreateProfileJsonSketchCurveOnNamedPlanes(
                    solid,
                    height,
                    L"CDEX_EXTRUDE_PLACE",
                    orient_ref_w,
                    &local_errors,
                    extrude_log,
                    sizeof(extrude_log));
                custom_plane_status = block_status;
            }
        }
        CodexAppendDebugFile("stage=after_plane_plus_profile_json_extrude_create");
        if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            char fragment[320];
            snprintf(
                fragment,
                sizeof(fragment),
                "; plane+profile_json extrude succeeded file=%s ref=%s place=%.3f orient_ref=%s orient_offset=%.3f height=%.3f",
                actions.extrude_profile_json_file,
                place_ref_src,
                place_offset,
                orient_ref_src,
                orient_offset,
                height);
            CodexAppendText(summary, sizeof(summary), fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "plane plus profile_json extrude", custom_plane_status, &local_errors, extrude_log[0] != '\0' ? extrude_log : create_orient_log[0] != '\0' ? create_orient_log : create_place_log);
        }
        CodexClearLoadedProfileJson();
    }
    else if (CodexActionHasValue(actions.sketch_reference))
    {
        const char *sketch_profile = CodexActionHasValue(actions.sketch_profile) ? actions.sketch_profile : "rectangle";
        const char *place_ref_src = actions.sketch_reference;
        const char *orient_ref_src = CodexActionHasValue(actions.sketch_orient_reference) ? actions.sketch_orient_reference : "TOP";
        double place_offset = CodexActionHasValue(actions.sketch_offset) ? CodexActionToDouble(actions.sketch_offset) : 6.0;
        double orient_offset = CodexActionHasValue(actions.sketch_orient_offset) ? CodexActionToDouble(actions.sketch_orient_offset) : 10.0;
        double length = CodexActionHasValue(actions.sketch_length) ? CodexActionToDouble(actions.sketch_length) : 80.0;
        double width = CodexActionHasValue(actions.sketch_width) ? CodexActionToDouble(actions.sketch_width) : 50.0;
        wchar_t place_ref_w[64];
        wchar_t orient_ref_w[64];
        char create_place_log[512] = "";
        char create_orient_log[512] = "";
        char sketch_log[768] = "";
        ProErrorlist local_errors;

        memset(place_ref_w, 0, sizeof(place_ref_w));
        memset(orient_ref_w, 0, sizeof(orient_ref_w));
        memset(&local_errors, 0, sizeof(local_errors));

        CodexAppendDebugFile("stage=before_plane_sketch_create");
        if (_stricmp(sketch_profile, "rectangle") != 0)
        {
            custom_plane_status = PRO_TK_UNSUPPORTED;
            snprintf(sketch_log, sizeof(sketch_log), "; unsupported sketch profile=%s; current packaged sketch interface supports rectangle only", sketch_profile);
        }
        else if (MultiByteToWideChar(CP_UTF8, 0, place_ref_src, -1, place_ref_w, (int)(sizeof(place_ref_w) / sizeof(place_ref_w[0]))) <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
            CodexAppendDebugFile("plane_sketch_place_reference_utf8_to_wide_failed");
        }
        else if (MultiByteToWideChar(CP_UTF8, 0, orient_ref_src, -1, orient_ref_w, (int)(sizeof(orient_ref_w) / sizeof(orient_ref_w[0]))) <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
            CodexAppendDebugFile("plane_sketch_orient_reference_utf8_to_wide_failed");
        }
        else
        {
            custom_plane_status = CodexCreateDatumPlaneFromNamedReference(
                solid,
                place_ref_w,
                place_offset,
                L"CDEX_SKETCH_PLACE_ONLY",
                create_place_log,
                sizeof(create_place_log));
            if (custom_plane_status == PRO_TK_NO_ERROR)
            {
                custom_plane_status = CodexCreateDatumPlaneFromNamedReference(
                    solid,
                    orient_ref_w,
                    orient_offset,
                    L"CDEX_SKETCH_ORIENT_ONLY",
                    create_orient_log,
                    sizeof(create_orient_log));
            }
            if (custom_plane_status == PRO_TK_NO_ERROR)
            {
                custom_plane_status = CodexCreateRectangleSketchOnlyOnNamedPlanes(
                    solid,
                    length,
                    width,
                    L"CDEX_SKETCH_PLACE_ONLY",
                    L"CDEX_SKETCH_ORIENT_ONLY",
                    &local_errors,
                    sketch_log,
                    sizeof(sketch_log));
            }
        }
        CodexAppendDebugFile("stage=after_plane_sketch_create");
        if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            char fragment[256];
            snprintf(
                fragment,
                sizeof(fragment),
                "; plane sketch created profile=%s ref=%s place=%.3f orient=%.3f size=%.3fx%.3f",
                sketch_profile,
                place_ref_src,
                place_offset,
                orient_offset,
                length,
                width);
            CodexAppendText(summary, sizeof(summary), fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "plane sketch", custom_plane_status, &local_errors, sketch_log[0] != '\0' ? sketch_log : create_orient_log[0] != '\0' ? create_orient_log : create_place_log);
        }
    }
    else if (CodexActionHasValue(actions.datum_plane_chain_reference))
    {
        double offset1 = CodexActionHasValue(actions.datum_plane_chain_offset1) ? CodexActionToDouble(actions.datum_plane_chain_offset1) : 6.0;
        double offset2 = CodexActionHasValue(actions.datum_plane_chain_offset2) ? CodexActionToDouble(actions.datum_plane_chain_offset2) : 4.0;
        wchar_t reference_name_w[64];
        int wide_len = 0;

        CodexAppendDebugFile("stage=before_chained_datum_plane_create");
        memset(reference_name_w, 0, sizeof(reference_name_w));
        wide_len = MultiByteToWideChar(CP_UTF8, 0, actions.datum_plane_chain_reference, -1, reference_name_w, (int)(sizeof(reference_name_w) / sizeof(reference_name_w[0])));
        if (wide_len <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
            CodexAppendDebugFile("chained_datum_plane_reference_utf8_to_wide_failed");
        }
        else
        {
            custom_plane_status = CodexCreateChainedOffsetDatumPlanes(
                solid,
                reference_name_w,
                offset1,
                offset2,
                custom_plane_debug,
                sizeof(custom_plane_debug));
        }
        CodexAppendDebugFile("stage=after_chained_datum_plane_create");
        if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            char fragment[256];
            snprintf(
                fragment,
                sizeof(fragment),
                "; chained datum planes created from %s offsets %.3f -> %.3f",
                actions.datum_plane_chain_reference,
                offset1,
                offset2);
            CodexAppendText(summary, sizeof(summary), fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "chained datum planes", custom_plane_status, NULL, custom_plane_debug);
        }
    }
    else if (CodexActionHasValue(actions.extrude_reference) || CodexActionHasValue(actions.plane_block_reference))
    {
        const char *extrude_profile = CodexActionHasValue(actions.extrude_profile) ? actions.extrude_profile : "rectangle";
        const char *place_ref_src = CodexActionHasValue(actions.extrude_reference) ? actions.extrude_reference : actions.plane_block_reference;
        const char *orient_ref_src = CodexActionHasValue(actions.extrude_orient_reference) ? actions.extrude_orient_reference : (CodexActionHasValue(actions.plane_block_orient_reference) ? actions.plane_block_orient_reference : "TOP");
        double place_offset = CodexActionHasValue(actions.extrude_offset) ? CodexActionToDouble(actions.extrude_offset) : (CodexActionHasValue(actions.plane_block_offset) ? CodexActionToDouble(actions.plane_block_offset) : 6.0);
        double orient_offset = CodexActionHasValue(actions.extrude_orient_offset) ? CodexActionToDouble(actions.extrude_orient_offset) : (CodexActionHasValue(actions.plane_block_orient_offset) ? CodexActionToDouble(actions.plane_block_orient_offset) : 10.0);
        double length = CodexActionHasValue(actions.extrude_length) ? CodexActionToDouble(actions.extrude_length) : (CodexActionHasValue(actions.plane_block_length) ? CodexActionToDouble(actions.plane_block_length) : 80.0);
        double width = CodexActionHasValue(actions.extrude_width) ? CodexActionToDouble(actions.extrude_width) : (CodexActionHasValue(actions.plane_block_width) ? CodexActionToDouble(actions.plane_block_width) : 50.0);
        double height = CodexActionHasValue(actions.extrude_height) ? CodexActionToDouble(actions.extrude_height) : (CodexActionHasValue(actions.plane_block_height) ? CodexActionToDouble(actions.plane_block_height) : 20.0);
        wchar_t place_ref_w[64];
        wchar_t orient_ref_w[64];
        char create_place_log[512] = "";
        char create_orient_log[512] = "";
        char extrude_log[768] = "";
        ProErrorlist local_errors;

        memset(place_ref_w, 0, sizeof(place_ref_w));
        memset(orient_ref_w, 0, sizeof(orient_ref_w));
        memset(&local_errors, 0, sizeof(local_errors));

        CodexAppendDebugFile("stage=before_plane_plus_extrude_create");
        if (_stricmp(extrude_profile, "rectangle") != 0)
        {
            custom_plane_status = PRO_TK_UNSUPPORTED;
            snprintf(extrude_log, sizeof(extrude_log), "; unsupported extrude profile=%s; current packaged interface supports rectangle only", extrude_profile);
        }
        else if (MultiByteToWideChar(CP_UTF8, 0, place_ref_src, -1, place_ref_w, (int)(sizeof(place_ref_w) / sizeof(place_ref_w[0]))) <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
            CodexAppendDebugFile("plane_plus_extrude_place_reference_utf8_to_wide_failed");
        }
        else
        {
            if (MultiByteToWideChar(CP_UTF8, 0, orient_ref_src, -1, orient_ref_w, (int)(sizeof(orient_ref_w) / sizeof(orient_ref_w[0]))) <= 0)
            {
                custom_plane_status = PRO_TK_BAD_INPUTS;
                CodexAppendDebugFile("plane_plus_extrude_orient_reference_utf8_to_wide_failed");
            }
            else
            {
                custom_plane_status = CodexCreateDatumPlaneFromNamedReference(
                    solid,
                    place_ref_w,
                    place_offset,
                    L"CDEX_EXTRUDE_PLACE",
                    create_place_log,
                    sizeof(create_place_log));
                if (custom_plane_status == PRO_TK_NO_ERROR)
                {
                    block_status = CodexCreateRectangleSketchProtrusionOnNamedPlanes(
                        solid,
                        length,
                        width,
                        height,
                        L"CDEX_EXTRUDE_PLACE",
                        place_ref_w,
                        orient_ref_w,
                        &local_errors,
                        extrude_log,
                        sizeof(extrude_log));
                    custom_plane_status = block_status;
                }
            }
        }
        CodexAppendDebugFile("stage=after_plane_plus_extrude_create");
        if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            char fragment[256];
            snprintf(
                fragment,
                sizeof(fragment),
                "; plane+extrude succeeded profile=%s ref=%s place=%.3f orient_ref=%s orient_offset=%.3f size=%.3fx%.3fx%.3f",
                extrude_profile,
                place_ref_src,
                place_offset,
                orient_ref_src,
                orient_offset,
                length,
                width,
                height);
            CodexAppendText(summary, sizeof(summary), fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "plane plus extrude", custom_plane_status, &local_errors, extrude_log[0] != '\0' ? extrude_log : create_orient_log[0] != '\0' ? create_orient_log : create_place_log);
        }
    }
    else if (CodexActionHasValue(actions.datum_plane_reference))
    {
        double offset_value = CodexActionHasValue(actions.datum_plane_offset) ? CodexActionToDouble(actions.datum_plane_offset) : 5.0;
        wchar_t reference_name_w[64];
        int wide_len = 0;
        int axis_type = PRO_DTMPLN_OFF_CSYS_X;
        char axis_log[128] = "";
        ProSelection csys_sel = NULL;
        int use_origin_mode = (CodexActionHasValue(actions.datum_plane_mode) && _stricmp(actions.datum_plane_mode, "origin") == 0);
        CodexAppendDebugFile("stage=before_named_datum_plane_create");
        if (use_origin_mode)
        {
            custom_plane_status = CodexMapNamedDatumReferenceToCsysAxis(
                actions.datum_plane_reference,
                &axis_type,
                axis_log,
                sizeof(axis_log));
            if (custom_plane_status == PRO_TK_NO_ERROR)
            {
                CodexAppendDebugFile(axis_log);
                custom_plane_status = CodexFindNamedCsysSelection(solid, L"PRT_CSYS_DEF", &csys_sel);
                {
                    char csys_log[128];
                    snprintf(
                        csys_log,
                        sizeof(csys_log),
                        "named_datum_plane_find_csys=%d(%s)",
                        custom_plane_status,
                        CodexErrorLabel(custom_plane_status));
                    CodexAppendDebugFile(csys_log);
                }
            }
            if (custom_plane_status == PRO_TK_NO_ERROR)
            {
                custom_plane_status = CodexCreateCsysOffsetDatumPlane(
                    solid,
                    csys_sel,
                    axis_type,
                    offset_value,
                    custom_plane_debug,
                    sizeof(custom_plane_debug));
            }
        }
        else
        {
            memset(reference_name_w, 0, sizeof(reference_name_w));
            wide_len = MultiByteToWideChar(CP_UTF8, 0, actions.datum_plane_reference, -1, reference_name_w, (int)(sizeof(reference_name_w) / sizeof(reference_name_w[0])));
            if (wide_len <= 0)
            {
                custom_plane_status = PRO_TK_BAD_INPUTS;
                CodexAppendDebugFile("named_datum_plane_reference_utf8_to_wide_failed");
            }
            else
            {
                custom_plane_status = CodexCreateDatumPlaneFromNamedReference(
                    solid,
                    reference_name_w,
                    offset_value,
                    L"CDEX_PLANE_OFFSET_DTMPLN",
                    custom_plane_debug,
                    sizeof(custom_plane_debug));
            }
        }
        if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            char ok_log[160];
            snprintf(
                ok_log,
                sizeof(ok_log),
                "named_datum_plane_reference=%s;offset=%.3f;mode=%s",
                actions.datum_plane_reference,
                offset_value,
                use_origin_mode ? "origin" : "plane");
            CodexAppendDebugFile(ok_log);
        }
        CodexAppendDebugFile("stage=after_named_datum_plane_create");
        if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            char fragment[256];
            snprintf(
                fragment,
                sizeof(fragment),
                "; datum plane created from %s offset %.3f (%s)",
                actions.datum_plane_reference,
                offset_value,
                use_origin_mode ? "origin-csys" : "plane-normal");
            CodexAppendText(summary, sizeof(summary), fragment);
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "named datum plane", custom_plane_status, NULL, custom_plane_debug);
        }
        if (csys_sel != NULL) ProSelectionFree(&csys_sel);
    }
    else if (CodexActionHasValue(actions.test_custom_planes))
    {
        CodexAppendDebugFile("stage=before_custom_plane_test");
        custom_plane_status = CodexCustomPlanePreflight(
            solid,
            &preflight_seed_place,
            &preflight_seed_orient,
            &preflight_seed_aux,
            custom_plane_debug,
            sizeof(custom_plane_debug));
        CodexAppendDebugFile("stage=after_custom_plane_test");
        if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, sizeof(summary), "; custom plane preflight passed");
        }
        else
        {
            char fragment[256];
            snprintf(fragment, sizeof(fragment), "; custom plane preflight failed(%d)", custom_plane_status);
            CodexAppendText(summary, sizeof(summary), fragment);
            if (custom_plane_debug[0] != '\0')
            {
                CodexAppendText(summary, sizeof(summary), "; ");
                CodexAppendText(summary, sizeof(summary), custom_plane_debug);
            }
        }
    }
    else if (CodexActionHasValue(actions.test_custom_plane_place))
    {
        CodexAppendDebugFile("stage=before_custom_place_plane_test");
        custom_plane_status = CodexCreateDatumPlaneFromNamedReference(
            solid,
            L"FRONT",
            5.0,
            L"CDEX_SKETCH_PLACE",
            custom_plane_debug,
            sizeof(custom_plane_debug));
        if (custom_plane_status != PRO_TK_NO_ERROR)
        {
            CodexAppendDebugFile("custom_place_branch=fallback_default_plane_begin");
            custom_plane_status = CodexCreateDefaultDatumPlane(
                solid,
                PRO_DTMPLN_DEF_X,
                custom_plane_debug,
                sizeof(custom_plane_debug));
            {
                char fallback_line[160];
                snprintf(
                    fallback_line,
                    sizeof(fallback_line),
                    "custom_place_branch=fallback_default_plane_done;%d(%s)",
                    custom_plane_status,
                    CodexErrorLabel(custom_plane_status));
                CodexAppendDebugFile(fallback_line);
            }
        }
        CodexAppendDebugFile("stage=after_custom_place_plane_test");
        if (custom_plane_status == PRO_TK_NO_ERROR)
            CodexAppendText(summary, sizeof(summary), "; custom place plane created");
        else
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "custom place plane", custom_plane_status, NULL, custom_plane_debug);
    }
    else if (CodexActionHasValue(actions.test_custom_plane_orient))
    {
        CodexAppendDebugFile("stage=before_custom_orient_plane_test");
        custom_plane_status = CodexCreateDatumPlaneFromNamedReference(
            solid,
            L"TOP",
            10.0,
            L"CDEX_SKETCH_ORIENT",
            custom_plane_debug,
            sizeof(custom_plane_debug));
        CodexAppendDebugFile("stage=after_custom_orient_plane_test");
        if (custom_plane_status == PRO_TK_NO_ERROR)
            CodexAppendText(summary, sizeof(summary), "; custom orient plane created");
        else
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "custom orient plane", custom_plane_status, NULL, custom_plane_debug);
    }
    else if (CodexActionHasValue(actions.test_custom_plane_aux))
    {
        CodexAppendDebugFile("stage=before_custom_aux_plane_test");
        custom_plane_status = CodexCreateDatumPlaneFromNamedReference(
            solid,
            L"RIGHT",
            15.0,
            L"CDEX_SKETCH_AUX",
            custom_plane_debug,
            sizeof(custom_plane_debug));
        CodexAppendDebugFile("stage=after_custom_aux_plane_test");
        if (custom_plane_status == PRO_TK_NO_ERROR)
            CodexAppendText(summary, sizeof(summary), "; custom aux plane created");
        else
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "custom aux plane", custom_plane_status, NULL, custom_plane_debug);
    }
    else if (CodexActionHasValue(actions.phone_length) &&
        CodexActionHasValue(actions.phone_width) &&
        CodexActionHasValue(actions.phone_thickness))
    {
        double camera_length = CodexActionHasValue(actions.phone_camera_length) ? CodexActionToDouble(actions.phone_camera_length) : 24.0;
        double camera_width = CodexActionHasValue(actions.phone_camera_width) ? CodexActionToDouble(actions.phone_camera_width) : 12.0;
        double camera_height = CodexActionHasValue(actions.phone_camera_height) ? CodexActionToDouble(actions.phone_camera_height) : 2.0;

        CodexAppendDebugFile("stage=before_phone_body_creation");
        phone_status = CodexCreateRectangleSketchCurve(
            solid,
            CodexActionToDouble(actions.phone_length),
            CodexActionToDouble(actions.phone_width),
            CodexActionToDouble(actions.phone_thickness),
            &phone_errors,
            phone_debug,
            sizeof(phone_debug));
        CodexAppendDebugFile("stage=after_phone_body_creation");
        if (phone_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, sizeof(summary), "; phone body created");
            CodexAppendDebugFile("stage=before_phone_camera_island_creation");
            phone_status = CodexCreatePhoneCameraIslandFeature(
                solid,
                CodexActionToDouble(actions.phone_length),
                CodexActionToDouble(actions.phone_width),
                camera_length,
                camera_width,
                camera_height,
                &phone_errors,
                phone_debug,
                sizeof(phone_debug));
            CodexAppendDebugFile("stage=after_phone_camera_island_creation");
            if (phone_status == PRO_TK_NO_ERROR)
            {
                CodexAppendText(summary, sizeof(summary), "; camera island created");
                if (CodexActionHasValue(actions.slot_length) && CodexActionHasValue(actions.slot_width))
                {
                    CodexAppendDebugFile("stage=before_slot_cut_creation");
                    slot_status = CodexCreateCenteredSlotCut(
                        solid,
                        CodexActionToDouble(actions.slot_length),
                        CodexActionToDouble(actions.slot_width),
                        &slot_errors,
                        slot_debug,
                        sizeof(slot_debug));
                    CodexAppendDebugFile("stage=after_slot_cut_creation");
                    if (slot_status == PRO_TK_NO_ERROR)
                    {
                        CodexAppendText(summary, sizeof(summary), "; slot cut created");
                    }
                    else
                    {
                        CodexAppendFeatureFailureSummary(summary, sizeof(summary), "slot cut", slot_status, &slot_errors, slot_debug);
                    }
                }
                if (CodexActionHasValue(actions.round_radius))
                {
                    CodexAppendDebugFile("stage=before_round_creation");
                    round_status = CodexCreatePrimaryRoundEdges(
                        solid,
                        CodexActionToDouble(actions.round_radius),
                        &round_errors,
                        round_debug,
                        sizeof(round_debug));
                    CodexAppendDebugFile("stage=after_round_creation");
                    if (round_status == PRO_TK_NO_ERROR)
                    {
                        CodexAppendText(summary, sizeof(summary), "; round created");
                    }
                    else
                    {
                        CodexAppendFeatureFailureSummary(summary, sizeof(summary), "round", round_status, &round_errors, round_debug);
                    }
                }
            }
            else
            {
                CodexAppendFeatureFailureSummary(summary, sizeof(summary), "camera island", phone_status, &phone_errors, phone_debug);
            }
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "phone body", phone_status, &phone_errors, phone_debug);
        }
    }
    else if (CodexActionHasValue(actions.hex_size))
    {
        CodexAppendDebugFile("stage=before_hex_prism_creation");
        block_status = CodexCreateHexPrismFeature(
            solid,
            CodexActionToDouble(actions.hex_size),
            CodexActionHasValue(actions.hex_height) ? CodexActionToDouble(actions.hex_height) : 20.0,
            &block_errors,
            block_debug,
            sizeof(block_debug));
        CodexAppendDebugFile("stage=after_hex_prism_creation");
        if (block_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, sizeof(summary), "; hex prism feature created");
            if (CodexActionHasValue(actions.round_radius))
            {
                CodexAppendDebugFile("stage=before_round_creation");
                round_status = CodexCreatePrimaryRoundEdges(
                    solid,
                    CodexActionToDouble(actions.round_radius),
                    &round_errors,
                    round_debug,
                    sizeof(round_debug));
                CodexAppendDebugFile("stage=after_round_creation");
                if (round_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; round created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "round", round_status, &round_errors, round_debug);
                }
            }
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "hex prism", block_status, &block_errors, block_debug);
        }
    }
    else if (CodexActionHasValue(actions.l_length) &&
        CodexActionHasValue(actions.l_width) &&
        CodexActionHasValue(actions.l_height))
    {
        CodexAppendDebugFile("stage=before_l_prism_creation");
        block_status = CodexCreateLPrismFeature(
            solid,
            CodexActionToDouble(actions.l_length),
            CodexActionToDouble(actions.l_width),
            CodexActionToDouble(actions.l_height),
            &block_errors,
            block_debug,
            sizeof(block_debug));
        CodexAppendDebugFile("stage=after_l_prism_creation");
        if (block_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, sizeof(summary), "; l prism feature created");
            if (CodexActionHasValue(actions.round_radius))
            {
                CodexAppendDebugFile("stage=before_round_creation");
                round_status = CodexCreatePrimaryRoundEdges(
                    solid,
                    CodexActionToDouble(actions.round_radius),
                    &round_errors,
                    round_debug,
                    sizeof(round_debug));
                CodexAppendDebugFile("stage=after_round_creation");
                if (round_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; round created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "round", round_status, &round_errors, round_debug);
                }
            }
            if (CodexActionHasValue(actions.round2_radius))
            {
                CodexAppendDebugFile("stage=before_round_secondary_creation");
                round_status = CodexCreatePrimaryRoundEdges(
                    solid,
                    CodexActionToDouble(actions.round2_radius),
                    &round_errors,
                    round_debug,
                    sizeof(round_debug));
                CodexAppendDebugFile("stage=after_round_secondary_creation");
                if (round_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; secondary round created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "secondary round", round_status, &round_errors, round_debug);
                }
            }
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "l prism", block_status, &block_errors, block_debug);
        }
    }
    else if (CodexActionHasValue(actions.bracket_length) &&
        CodexActionHasValue(actions.bracket_width) &&
        CodexActionHasValue(actions.bracket_height))
    {
        int ribs = CodexActionToInt(actions.bracket_ribs);
        CodexAppendDebugFile("stage=before_bracket_creation");
        block_status = CodexCreateBracketFeature(
            solid,
            CodexActionToDouble(actions.bracket_length),
            CodexActionToDouble(actions.bracket_width),
            CodexActionToDouble(actions.bracket_height),
            &block_errors,
            block_debug,
            sizeof(block_debug));
        CodexAppendDebugFile("stage=after_bracket_creation");
        if (block_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, sizeof(summary), "; bracket feature created");
            rib_status = CodexRunBracketFollowupFeature(
                solid,
                &actions,
                &rib_errors,
                rib_debug,
                sizeof(rib_debug));
            CodexAppendBracketFollowupSummary(
                summary,
                sizeof(summary),
                ribs,
                rib_status,
                &rib_errors,
                rib_debug);
            if (CodexActionHasValue(actions.hole_diameter))
            {
                CodexAppendDebugFile("stage=before_through_hole_creation");
                hole_status = CodexCreateCenteredThroughHole(
                    solid,
                    CodexActionToDouble(actions.hole_diameter),
                    &hole_errors,
                    hole_debug,
                    sizeof(hole_debug));
                CodexAppendDebugFile("stage=after_through_hole_creation");
                if (hole_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; through hole created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "through hole", hole_status, &hole_errors, hole_debug);
                }
            }
            if (CodexActionHasValue(actions.slot_length) && CodexActionHasValue(actions.slot_width))
            {
                CodexAppendDebugFile("stage=before_slot_cut_creation");
                slot_status = CodexCreateCenteredSlotCut(
                    solid,
                    CodexActionToDouble(actions.slot_length),
                    CodexActionToDouble(actions.slot_width),
                    &slot_errors,
                    slot_debug,
                    sizeof(slot_debug));
                CodexAppendDebugFile("stage=after_slot_cut_creation");
                if (slot_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; slot cut created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "slot cut", slot_status, &slot_errors, slot_debug);
                }
            }
            if (CodexActionHasValue(actions.slot2_length) && CodexActionHasValue(actions.slot2_width))
            {
                CodexAppendDebugFile("stage=before_slot_cut_secondary_creation");
                slot_status = CodexCreateCenteredSlotCut(
                    solid,
                    CodexActionToDouble(actions.slot2_length),
                    CodexActionToDouble(actions.slot2_width),
                    &slot_errors,
                    slot_debug,
                    sizeof(slot_debug));
                CodexAppendDebugFile("stage=after_slot_cut_secondary_creation");
                if (slot_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; secondary slot cut created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "secondary slot cut", slot_status, &slot_errors, slot_debug);
                }
            }
            if (CodexActionHasValue(actions.round_radius))
            {
                CodexAppendDebugFile("stage=before_round_creation");
                round_status = CodexCreatePrimaryRoundEdges(
                    solid,
                    CodexActionToDouble(actions.round_radius),
                    &round_errors,
                    round_debug,
                    sizeof(round_debug));
                CodexAppendDebugFile("stage=after_round_creation");
                if (round_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; round created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "round", round_status, &round_errors, round_debug);
                }
            }
            if (CodexActionHasValue(actions.round2_radius))
            {
                CodexAppendDebugFile("stage=before_round_secondary_creation");
                round_status = CodexCreatePrimaryRoundEdges(
                    solid,
                    CodexActionToDouble(actions.round2_radius),
                    &round_errors,
                    round_debug,
                    sizeof(round_debug));
                CodexAppendDebugFile("stage=after_round_secondary_creation");
                if (round_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; secondary round created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "secondary round", round_status, &round_errors, round_debug);
                }
            }
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "bracket feature", block_status, &block_errors, block_debug);
        }
    }
    else if (CodexActionHasValue(actions.cylinder_diameter))
    {
        CodexAppendDebugFile("stage=before_cylinder_creation");
        block_status = CodexCreateCylinderFeature(
            solid,
            CodexActionToDouble(actions.cylinder_diameter),
            CodexActionToDouble(actions.cylinder_height),
            &block_errors,
            block_debug,
            sizeof(block_debug));
        CodexAppendDebugFile("stage=after_cylinder_creation");
        if (block_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, sizeof(summary), "; cylinder feature created");
            if (CodexActionHasValue(actions.hole_diameter))
            {
                CodexAppendDebugFile("stage=before_through_hole_creation");
                hole_status = CodexCreateCenteredThroughHole(
                    solid,
                    CodexActionToDouble(actions.hole_diameter),
                    &hole_errors,
                    hole_debug,
                    sizeof(hole_debug));
                CodexAppendDebugFile("stage=after_through_hole_creation");
                if (hole_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; through hole created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "through hole", hole_status, &hole_errors, hole_debug);
                }
            }
            if (CodexActionHasValue(actions.slot_length) && CodexActionHasValue(actions.slot_width))
            {
                CodexAppendDebugFile("stage=before_slot_cut_creation");
                slot_status = CodexCreateCenteredSlotCut(
                    solid,
                    CodexActionToDouble(actions.slot_length),
                    CodexActionToDouble(actions.slot_width),
                    &slot_errors,
                    slot_debug,
                    sizeof(slot_debug));
                CodexAppendDebugFile("stage=after_slot_cut_creation");
                if (slot_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; slot cut created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "slot cut", slot_status, &slot_errors, slot_debug);
                }
            }
            if (CodexActionHasValue(actions.round_radius))
            {
                CodexAppendDebugFile("stage=before_round_creation");
                round_status = CodexCreatePrimaryRoundEdges(
                    solid,
                    CodexActionToDouble(actions.round_radius),
                    &round_errors,
                    round_debug,
                    sizeof(round_debug));
                CodexAppendDebugFile("stage=after_round_creation");
                if (round_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; round created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "round", round_status, &round_errors, round_debug);
                }
            }
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "cylinder feature", block_status, &block_errors, block_debug);
        }
    }
    else if (CodexActionHasValue(actions.block_length) &&
             CodexActionHasValue(actions.block_width) &&
             CodexActionHasValue(actions.block_height))
    {
        CodexAppendDebugFile("stage=before_sketch_creation");
        block_status = CodexCreateRectangleSketchCurve(
            solid,
            CodexActionToDouble(actions.block_length),
            CodexActionToDouble(actions.block_width),
            CodexActionToDouble(actions.block_height),
            &block_errors,
            block_debug,
            sizeof(block_debug));
        CodexAppendDebugFile("stage=after_sketch_creation");
        if (block_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, sizeof(summary), "; block feature created");
            if (CodexActionHasValue(actions.hole_diameter))
            {
                CodexAppendDebugFile("stage=before_through_hole_creation");
                hole_status = CodexCreateCenteredThroughHole(
                    solid,
                    CodexActionToDouble(actions.hole_diameter),
                    &hole_errors,
                    hole_debug,
                    sizeof(hole_debug));
                CodexAppendDebugFile("stage=after_through_hole_creation");
                if (hole_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; through hole created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "through hole", hole_status, &hole_errors, hole_debug);
                }
            }
            if (CodexActionHasValue(actions.slot_length) && CodexActionHasValue(actions.slot_width))
            {
                CodexAppendDebugFile("stage=before_slot_cut_creation");
                slot_status = CodexCreateCenteredSlotCut(
                    solid,
                    CodexActionToDouble(actions.slot_length),
                    CodexActionToDouble(actions.slot_width),
                    &slot_errors,
                    slot_debug,
                    sizeof(slot_debug));
                CodexAppendDebugFile("stage=after_slot_cut_creation");
                if (slot_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; slot cut created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "slot cut", slot_status, &slot_errors, slot_debug);
                }
            }
            if (CodexActionHasValue(actions.round_radius))
            {
                CodexAppendDebugFile("stage=before_round_creation");
                round_status = CodexCreatePrimaryRoundEdges(
                    solid,
                    CodexActionToDouble(actions.round_radius),
                    &round_errors,
                    round_debug,
                    sizeof(round_debug));
                CodexAppendDebugFile("stage=after_round_creation");
                if (round_status == PRO_TK_NO_ERROR)
                {
                    CodexAppendText(summary, sizeof(summary), "; round created");
                }
                else
                {
                    CodexAppendFeatureFailureSummary(summary, sizeof(summary), "round", round_status, &round_errors, round_debug);
                }
            }
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "block feature", block_status, &block_errors, block_debug);
        }
    }
    else if (CodexActionHasValue(actions.hole_diameter))
    {
        CodexAppendDebugFile("stage=before_through_hole_creation");
        hole_status = CodexCreateCenteredThroughHole(
            solid,
            CodexActionToDouble(actions.hole_diameter),
            &hole_errors,
            hole_debug,
            sizeof(hole_debug));
        CodexAppendDebugFile("stage=after_through_hole_creation");
        if (hole_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, sizeof(summary), "; through hole created");
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "through hole", hole_status, &hole_errors, hole_debug);
        }
    }
    else if (CodexActionHasValue(actions.slot_length) && CodexActionHasValue(actions.slot_width))
    {
        CodexAppendDebugFile("stage=before_slot_cut_creation");
        slot_status = CodexCreateCenteredSlotCut(
            solid,
            CodexActionToDouble(actions.slot_length),
            CodexActionToDouble(actions.slot_width),
            &slot_errors,
            slot_debug,
            sizeof(slot_debug));
        CodexAppendDebugFile("stage=after_slot_cut_creation");
        if (slot_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, sizeof(summary), "; slot cut created");
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "slot cut", slot_status, &slot_errors, slot_debug);
        }
    }
    else if (CodexActionHasValue(actions.round_radius))
    {
        CodexAppendDebugFile("stage=before_round_creation");
        round_status = CodexCreatePrimaryRoundEdges(
            solid,
            CodexActionToDouble(actions.round_radius),
            &round_errors,
            round_debug,
            sizeof(round_debug));
        CodexAppendDebugFile("stage=after_round_creation");
        if (round_status == PRO_TK_NO_ERROR)
        {
            CodexAppendText(summary, sizeof(summary), "; round created");
        }
        else
        {
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "round", round_status, &round_errors, round_debug);
        }
    }
    else
    {
        if (!CodexActionHasValue(actions.analyze_current_solid))
        {
            CodexAppendText(summary, sizeof(summary), "; no create_phone, create_bracket, create_block, create_cylinder, analyze_current_solid or create_through_hole action");
            CodexAppendDebugFile("stage=skip_feature_creation_no_supported_action");
        }
    }

    if (CodexActionHasValue(actions.cut_reference))
    {
        const char *cut_profile = CodexActionHasValue(actions.cut_profile) ? actions.cut_profile : "rectangle";
        const char *place_ref_src = actions.cut_reference;
        const char *orient_ref_src = CodexActionHasValue(actions.cut_orient_reference) ? actions.cut_orient_reference : "TOP";
        double place_offset = CodexActionHasValue(actions.cut_offset) ? CodexActionToDouble(actions.cut_offset) : 6.0;
        double orient_offset = CodexActionHasValue(actions.cut_orient_offset) ? CodexActionToDouble(actions.cut_orient_offset) : 10.0;
        double length = CodexActionHasValue(actions.cut_length) ? CodexActionToDouble(actions.cut_length) : 40.0;
        double width = CodexActionHasValue(actions.cut_width) ? CodexActionToDouble(actions.cut_width) : 20.0;
        double height = CodexActionHasValue(actions.cut_height) ? CodexActionToDouble(actions.cut_height) : 10.0;
        int cut_std_direction;
        int cut_material_side;
        wchar_t place_ref_w[64];
        wchar_t orient_ref_w[64];
        char cut_place_log[512] = "";
        char cut_log[768] = "";
        ProErrorlist cut_errors;

        memset(place_ref_w, 0, sizeof(place_ref_w));
        memset(orient_ref_w, 0, sizeof(orient_ref_w));
        memset(&cut_errors, 0, sizeof(cut_errors));
        followup_cut_debug[0] = '\0';
        CodexChooseDefaultCutSide(place_ref_src, place_offset, &cut_std_direction, &cut_material_side);
        cut_std_direction = CodexParseCutDirectionValue(actions.cut_direction, cut_std_direction);
        cut_material_side = CodexParseCutMaterialSideValue(actions.cut_material_side, cut_material_side);

        CodexAppendDebugFile("stage=before_plane_plus_extrude_cut_create");
        if (_stricmp(cut_profile, "rectangle") != 0 && _stricmp(cut_profile, "profile_json") != 0)
        {
            custom_plane_status = PRO_TK_UNSUPPORTED;
            snprintf(cut_log, sizeof(cut_log), "; unsupported cut profile=%s; current packaged interface supports rectangle/profile_json only", cut_profile);
        }
        else if (MultiByteToWideChar(CP_UTF8, 0, place_ref_src, -1, place_ref_w, (int)(sizeof(place_ref_w) / sizeof(place_ref_w[0]))) <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
            CodexAppendDebugFile("plane_plus_cut_place_reference_utf8_to_wide_failed");
        }
        else if (MultiByteToWideChar(CP_UTF8, 0, orient_ref_src, -1, orient_ref_w, (int)(sizeof(orient_ref_w) / sizeof(orient_ref_w[0]))) <= 0)
        {
            custom_plane_status = PRO_TK_BAD_INPUTS;
            CodexAppendDebugFile("plane_plus_cut_orient_reference_utf8_to_wide_failed");
        }
        else
        {
            custom_plane_status = CodexCreateDatumPlaneFromNamedReference(
                solid,
                place_ref_w,
                place_offset,
                L"CDEX_CUT_PLACE",
                cut_place_log,
                sizeof(cut_place_log));
            if (custom_plane_status == PRO_TK_NO_ERROR)
            {
                if (_stricmp(cut_profile, "profile_json") == 0)
                {
                    CodexClearLoadedProfileJson();
                    custom_plane_status = CodexLoadProfileJsonFromFile(
                        actions.cut_profile_json_file,
                        cut_log,
                        sizeof(cut_log));
                    if (custom_plane_status == PRO_TK_NO_ERROR)
                    {
                        custom_plane_status = CodexCreateProfileJsonSketchCutOnNamedPlanes(
                            solid,
                            height,
                            L"CDEX_CUT_PLACE",
                            place_ref_w,
                            orient_ref_w,
                            cut_std_direction,
                            cut_material_side,
                            &cut_errors,
                            cut_log,
                            sizeof(cut_log));
                    }
                    CodexClearLoadedProfileJson();
                }
                else
                {
                    custom_plane_status = CodexCreateRectangleSketchCutOnNamedPlanes(
                        solid,
                        length,
                        width,
                        height,
                        L"CDEX_CUT_PLACE",
                        place_ref_w,
                        orient_ref_w,
                        cut_std_direction,
                        cut_material_side,
                        &cut_errors,
                        cut_log,
                        sizeof(cut_log));
                }
            }
        }
        CodexAppendDebugFile("stage=after_plane_plus_extrude_cut_create");
        if (custom_plane_status == PRO_TK_NO_ERROR)
        {
            char fragment[256];
            snprintf(
                fragment,
                sizeof(fragment),
                "; plane+extrude-cut succeeded profile=%s ref=%s place=%.3f orient_ref=%s orient_offset=%.3f size=%.3fx%.3fx%.3f",
                cut_profile,
                place_ref_src,
                place_offset,
                orient_ref_src,
                orient_offset,
                length,
                width,
                height);
            CodexAppendText(summary, sizeof(summary), fragment);
        }
        else
        {
            snprintf(
                followup_cut_debug,
                sizeof(followup_cut_debug),
                "%s",
                cut_log[0] != '\0' ? cut_log : cut_place_log);
            CodexAppendFeatureFailureSummary(summary, sizeof(summary), "plane plus extrude cut", custom_plane_status, &cut_errors, followup_cut_debug);
        }
    }

    CodexAppendDebugFile("stage=model_save_begin");
    save_status = ProMdlSave(current_model);
    {
        char save_line[96];
        snprintf(
            save_line,
            sizeof(save_line),
            "stage=model_save_done; status=%d(%s)",
            save_status,
            CodexErrorLabel(save_status));
        CodexAppendDebugFile(save_line);
    }
    if (save_status == PRO_TK_NO_ERROR)
    {
        CodexAppendText(summary, sizeof(summary), "; model saved");
    }
    else
    {
        char fragment[64];
        snprintf(fragment, sizeof(fragment), "; save failed(%d)", save_status);
        CodexAppendText(summary, sizeof(summary), fragment);
    }

    if (CodexActionHasValue(actions.test_custom_planes) ||
        CodexActionHasValue(actions.test_custom_plane_place) ||
        CodexActionHasValue(actions.test_custom_plane_orient) ||
        CodexActionHasValue(actions.test_custom_plane_aux))
    {
        snprintf(
            debug_report,
            sizeof(debug_report),
            "part=%s\nsummary=%s\nfeature=custom_planes_test\ncustom_plane_debug=%s\n",
            active_part_name,
            summary,
            custom_plane_debug[0] != '\0' ? custom_plane_debug : "(empty)");
        swprintf(
            message,
            PRO_LINE_SIZE,
            L"%S: %S. Full log: last_run_debug.txt",
            active_part_name,
            summary);
    }
    else if (CodexActionHasValue(actions.phone_length) &&
        CodexActionHasValue(actions.phone_width) &&
        CodexActionHasValue(actions.phone_thickness))
    {
        snprintf(
            debug_report,
            sizeof(debug_report),
            "part=%s\nsummary=%s\nfeature=phone\nlength=%s\nwidth=%s\nthickness=%s\ncamera_length=%s\ncamera_width=%s\ncamera_height=%s\nbody_debug=%s\ncamera_debug=%s\n",
            active_part_name,
            summary,
            actions.phone_length,
            actions.phone_width,
            actions.phone_thickness,
            CodexActionHasValue(actions.phone_camera_length) ? actions.phone_camera_length : "24",
            CodexActionHasValue(actions.phone_camera_width) ? actions.phone_camera_width : "12",
            CodexActionHasValue(actions.phone_camera_height) ? actions.phone_camera_height : "2",
            phone_debug[0] != '\0' ? phone_debug : "(empty)",
            phone_debug[0] != '\0' ? phone_debug : "(empty)");
        swprintf(
            message,
            PRO_LINE_SIZE,
            L"%S: %S. Full log: last_run_debug.txt",
            active_part_name,
            summary);
    }
    else if (CodexActionHasValue(actions.bracket_length) &&
        CodexActionHasValue(actions.bracket_width) &&
        CodexActionHasValue(actions.bracket_height))
    {
        snprintf(
            debug_report,
            sizeof(debug_report),
            "part=%s\nsummary=%s\nfeature=bracket\nlength=%s\nwidth=%s\nheight=%s\nribs=%s\nfeature_debug=%s\nrib_debug=%s\nhole_debug=%s\n",
            active_part_name,
            summary,
            actions.bracket_length,
            actions.bracket_width,
            actions.bracket_height,
            CodexActionHasValue(actions.bracket_ribs) ? actions.bracket_ribs : "0",
            block_debug[0] != '\0' ? block_debug : "(empty)",
            rib_debug[0] != '\0' ? rib_debug : "(empty)",
            hole_debug[0] != '\0' ? hole_debug : "(empty)");
        swprintf(
            message,
            PRO_LINE_SIZE,
            L"%S: %S. Full log: last_run_debug.txt",
            active_part_name,
            summary);
    }
    else if (CodexActionHasValue(actions.cylinder_diameter))
    {
        snprintf(
            debug_report,
            sizeof(debug_report),
            "part=%s\nsummary=%s\nfeature=cylinder\ndiameter=%s\nheight=%s\nfeature_debug=%s\nhole_debug=%s\n",
            active_part_name,
            summary,
            actions.cylinder_diameter,
            CodexActionHasValue(actions.cylinder_height) ? actions.cylinder_height : "(default:120)",
            block_debug[0] != '\0' ? block_debug : "(empty)",
            hole_debug[0] != '\0' ? hole_debug : "(empty)");
        swprintf(
            message,
            PRO_LINE_SIZE,
            L"%S: %S. Full log: last_run_debug.txt",
            active_part_name,
            summary);
    }
    else if (CodexActionHasValue(actions.block_length) &&
             CodexActionHasValue(actions.block_width) &&
             CodexActionHasValue(actions.block_height))
    {
        snprintf(
            debug_report,
            sizeof(debug_report),
            "part=%s\nsummary=%s\nfeature=block\nsketch_size=%sx%s\nfeature_height=%s\nfeature_debug=%s\nhole_debug=%s\n",
            active_part_name,
            summary,
            actions.block_length,
            actions.block_width,
            actions.block_height,
            block_debug[0] != '\0' ? block_debug : "(empty)",
            hole_debug[0] != '\0' ? hole_debug : "(empty)");
        swprintf(
            message,
            PRO_LINE_SIZE,
            L"%S: %S. Full log: last_run_debug.txt",
            active_part_name,
            summary);
    }
    else
    {
        snprintf(
            debug_report,
            sizeof(debug_report),
            "part=%s\nsummary=%s\nblock_debug=%s\nhole_debug=%s\n",
            active_part_name,
            summary,
            block_debug[0] != '\0' ? block_debug : "(empty)",
            hole_debug[0] != '\0' ? hole_debug : "(empty)");
        swprintf(message, PRO_LINE_SIZE, L"%S: %S. Full log: last_run_debug.txt", active_part_name, summary);
    }

    CodexAppendDebugFile("----summary----");
    CodexAppendDebugFile(debug_report);
    CodexAppendDebugFile("stage=execute_pending_job_return");
    if (custom_place_plane_sel != NULL) ProSelectionFree(&custom_place_plane_sel);
    if (custom_orient_plane_sel != NULL) ProSelectionFree(&custom_orient_plane_sel);
    if (custom_aux_plane_sel != NULL) ProSelectionFree(&custom_aux_plane_sel);
    if (preflight_seed_place != NULL) ProSelectionFree(&preflight_seed_place);
    if (preflight_seed_orient != NULL) ProSelectionFree(&preflight_seed_orient);
    if (preflight_seed_aux != NULL) ProSelectionFree(&preflight_seed_aux);
    CodexShowMessage(message);
    return 0;
}

static void CodexRegisterMenu(void)
{
    ProError status;
    ProFileName msg_file = L"codex_msgs.txt";
    uiCmdCmdId show_model_cmd_id;
    uiCmdCmdId read_job_cmd_id;
    uiCmdCmdId execute_job_cmd_id;
    uiCmdCmdId launch_prompt_cmd_id;
    uiCmdCmdId launch_server_cmd_id;

    status = ProCmdActionAdd(
        "CodexShowModel",
        (uiCmdCmdActFn)CodexShowModelCommand,
        uiProe2ndImmediate,
        CodexAccessDefault,
        PRO_B_TRUE,
        PRO_B_TRUE,
        &show_model_cmd_id);

    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_FOUND)
    {
        CodexShowMessage(L"Failed to register Codex command.");
        return;
    }

    status = ProCmdActionAdd(
        "CodexReadPendingJob",
        (uiCmdCmdActFn)CodexReadPendingJobCommand,
        uiProe2ndImmediate,
        CodexAccessDefault,
        PRO_B_TRUE,
        PRO_B_TRUE,
        &read_job_cmd_id);

    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_FOUND)
    {
        CodexShowMessage(L"Failed to register Copilot job command.");
        return;
    }

    status = ProCmdActionAdd(
        "CodexExecutePendingJob",
        (uiCmdCmdActFn)CodexExecutePendingJobCommand,
        uiProe2ndImmediate,
        CodexAccessDefault,
        PRO_B_TRUE,
        PRO_B_TRUE,
        &execute_job_cmd_id);

    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_FOUND)
    {
        CodexShowMessage(L"Failed to register Copilot execute command.");
        return;
    }

    status = ProCmdActionAdd(
        "CodexLaunchPromptScript",
        (uiCmdCmdActFn)CodexLaunchPromptScriptCommand,
        uiProe2ndImmediate,
        CodexAccessDefault,
        PRO_B_TRUE,
        PRO_B_TRUE,
        &launch_prompt_cmd_id);

    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_FOUND)
    {
        CodexShowMessage(L"Failed to register prompt launcher command.");
        return;
    }

    status = ProCmdActionAdd(
        "CodexLaunchServerScript",
        (uiCmdCmdActFn)CodexLaunchServerScriptCommand,
        uiProe2ndImmediate,
        CodexAccessDefault,
        PRO_B_TRUE,
        PRO_B_TRUE,
        &launch_server_cmd_id);

    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_FOUND)
    {
        CodexShowMessage(L"Failed to register server launcher command.");
        return;
    }

    status = ProMenubarMenuAdd(
        "CodexMenu",
        "Codex Menu Label",
        "Help",
        PRO_B_TRUE,
        L"codex_msgs.txt");

    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_FOUND)
    {
        CodexShowMessage(L"Failed to add Codex menu.");
        return;
    }

    status = ProMenubarmenuPushbuttonAdd(
        "CodexMenu",
        "CodexShowModelBtn",
        "Codex Show Model Label",
        "Codex Show Model Help",
        NULL,
        PRO_B_TRUE,
        show_model_cmd_id,
        msg_file);

    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_FOUND)
    {
        CodexShowMessage(L"Failed to add Codex button.");
    }

    status = ProMenubarmenuPushbuttonAdd(
        "CodexMenu",
        "CodexReadPendingJobBtn",
        "Codex Read Pending Job Label",
        "Codex Read Pending Job Help",
        "CodexShowModelBtn",
        PRO_B_TRUE,
        read_job_cmd_id,
        msg_file);

    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_FOUND)
    {
        CodexShowMessage(L"Failed to add Copilot job button.");
    }

    status = ProMenubarmenuPushbuttonAdd(
        "CodexMenu",
        "CodexExecutePendingJobBtn",
        "Codex Execute Pending Job Label",
        "Codex Execute Pending Job Help",
        "CodexReadPendingJobBtn",
        PRO_B_TRUE,
        execute_job_cmd_id,
        msg_file);

    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_FOUND)
    {
        CodexShowMessage(L"Failed to add Copilot execute button.");
    }

    status = ProMenubarmenuPushbuttonAdd(
        "CodexMenu",
        "CodexLaunchPromptScriptBtn",
        "Codex Launch Prompt Script Label",
        "Codex Launch Prompt Script Help",
        "CodexExecutePendingJobBtn",
        PRO_B_TRUE,
        launch_prompt_cmd_id,
        msg_file);

    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_FOUND)
    {
        CodexShowMessage(L"Failed to add prompt launcher button.");
    }

    status = ProMenubarmenuPushbuttonAdd(
        "CodexMenu",
        "CodexLaunchServerScriptBtn",
        "Codex Launch Server Script Label",
        "Codex Launch Server Script Help",
        "CodexLaunchPromptScriptBtn",
        PRO_B_TRUE,
        launch_server_cmd_id,
        msg_file);

    if (status != PRO_TK_NO_ERROR && status != PRO_TK_E_FOUND)
    {
        CodexShowMessage(L"Failed to add server launcher button.");
    }
}

int user_initialize(void)
{
    CodexShowMessage(L"Codex Toolkit Bridge loaded.");
    CodexRegisterMenu();

    return PRO_TK_NO_ERROR;
}

void user_terminate(void)
{
    CodexShowMessage(L"Codex Toolkit Bridge unloaded.");
}
