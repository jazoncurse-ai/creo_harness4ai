/* Auto-extracted profile/sketch pipeline implementation module. */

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

typedef enum CodexRevolveSectionEntityKind
{
    CODEX_REVOLVE_ENTITY_LINE = 1,
    CODEX_REVOLVE_ENTITY_CENTERLINE = 2,
    CODEX_REVOLVE_ENTITY_ARC = 3
} CodexRevolveSectionEntityKind;

typedef struct CodexRevolveSectionEntity
{
    CodexRevolveSectionEntityKind kind;
    int projection;
    double x1;
    double y1;
    double x2;
    double y2;
    double center_x;
    double center_y;
    double radius;
    double start_angle;
    double end_angle;
} CodexRevolveSectionEntity;

typedef struct CodexRevolveSectionProfile
{
    CodexRevolveSectionEntity entities[32];
    int entity_count;
} CodexRevolveSectionProfile;

static CodexRevolveSectionProfile g_codex_revolve_section_profile;
static int g_codex_revolve_section_loaded = 0;
static int g_codex_revolve_json_translation_enabled = 0;
static double g_codex_revolve_json_dx = 0.0;
static double g_codex_revolve_json_dy = 0.0;
static int g_codex_open_path_projection_context_enabled = 0;
static int g_codex_open_path_projected_ref_ids[2] = {-1, -1};
static int g_codex_open_path_translation_enabled = 0;
static double g_codex_open_path_dx = 0.0;
static double g_codex_open_path_dy = 0.0;
static int g_codex_closed_profile_projection_context_enabled = 0;
static int g_codex_closed_profile_projected_ref_ids[2] = {-1, -1};

static void CodexSetRevolveSectionJsonTranslation(
    int enabled,
    double dx,
    double dy)
{
    g_codex_revolve_json_translation_enabled = enabled ? 1 : 0;
    g_codex_revolve_json_dx = dx;
    g_codex_revolve_json_dy = dy;
}

static void CodexSetOpenPathProjectionContext(
    int enabled,
    int projected_ref_id0,
    int projected_ref_id1,
    double dx,
    double dy)
{
    g_codex_open_path_projection_context_enabled = enabled ? 1 : 0;
    g_codex_open_path_projected_ref_ids[0] = projected_ref_id0;
    g_codex_open_path_projected_ref_ids[1] = projected_ref_id1;
    g_codex_open_path_translation_enabled = enabled ? 1 : 0;
    g_codex_open_path_dx = dx;
    g_codex_open_path_dy = dy;
}

static void CodexSetClosedProfileProjectionContext(
    int enabled,
    int projected_ref_id0,
    int projected_ref_id1)
{
    g_codex_closed_profile_projection_context_enabled = enabled ? 1 : 0;
    g_codex_closed_profile_projected_ref_ids[0] = projected_ref_id0;
    g_codex_closed_profile_projected_ref_ids[1] = projected_ref_id1;
}

static void CodexInferRevolveProfileProjectionAnchor(
    const CodexRevolveSectionProfile *profile,
    double *anchor_x,
    int *has_anchor_x,
    double *anchor_y,
    int *has_anchor_y)
{
    int i;
    const double tol = 1e-6;

    if (anchor_x != NULL) *anchor_x = 0.0;
    if (has_anchor_x != NULL) *has_anchor_x = 0;
    if (anchor_y != NULL) *anchor_y = 0.0;
    if (has_anchor_y != NULL) *has_anchor_y = 0;

    if (profile == NULL)
    {
        return;
    }

    for (i = 0; i < profile->entity_count; ++i)
    {
        const CodexRevolveSectionEntity *entity = &profile->entities[i];
        if (entity->projection != 1 || entity->kind == CODEX_REVOLVE_ENTITY_ARC)
        {
            continue;
        }

        if (has_anchor_x != NULL && !(*has_anchor_x) && fabs(entity->x1 - entity->x2) <= tol)
        {
            if (anchor_x != NULL) *anchor_x = entity->x1;
            *has_anchor_x = 1;
        }
        if (has_anchor_y != NULL && !(*has_anchor_y) && fabs(entity->y1 - entity->y2) <= tol)
        {
            if (anchor_y != NULL) *anchor_y = entity->y1;
            *has_anchor_y = 1;
        }
    }

    /* Fallback when exported JSON does not carry projected entities. */
    if (has_anchor_x != NULL && !(*has_anchor_x))
    {
        for (i = 0; i < profile->entity_count; ++i)
        {
            const CodexRevolveSectionEntity *entity = &profile->entities[i];
            if (entity->kind == CODEX_REVOLVE_ENTITY_CENTERLINE && fabs(entity->x1 - entity->x2) <= tol)
            {
                if (anchor_x != NULL) *anchor_x = entity->x1;
                *has_anchor_x = 1;
                break;
            }
        }
    }

    if (has_anchor_y != NULL && !(*has_anchor_y) && has_anchor_x != NULL && *has_anchor_x)
    {
        for (i = 0; i < profile->entity_count; ++i)
        {
            const CodexRevolveSectionEntity *entity = &profile->entities[i];
            if (entity->kind != CODEX_REVOLVE_ENTITY_LINE || entity->projection == 1)
            {
                continue;
            }

            if (fabs(entity->x1 - *anchor_x) <= tol || fabs(entity->x2 - *anchor_x) <= tol)
            {
                double y_candidate = fabs(entity->x1 - *anchor_x) <= tol ? entity->y1 : entity->y2;
                if (anchor_y != NULL) *anchor_y = y_candidate;
                *has_anchor_y = 1;
                break;
            }
        }
    }
}

static void CodexInferLoadedRevolveProjectionAnchor(
    double *anchor_x,
    int *has_anchor_x,
    double *anchor_y,
    int *has_anchor_y)
{
    CodexInferRevolveProfileProjectionAnchor(
        &g_codex_revolve_section_profile,
        anchor_x,
        has_anchor_x,
        anchor_y,
        has_anchor_y);
}

static void CodexClearLoadedRevolveSectionJson(void)
{
    memset(&g_codex_revolve_section_profile, 0, sizeof(g_codex_revolve_section_profile));
    g_codex_revolve_section_loaded = 0;
    CodexSetRevolveSectionJsonTranslation(0, 0.0, 0.0);
    CodexSetOpenPathProjectionContext(0, -1, -1, 0.0, 0.0);
}

static ProError CodexParseRevolveSectionEntityObject(const char *object_text, void *app_data)
{
    CodexRevolveSectionProfile *profile = (CodexRevolveSectionProfile *)app_data;
    char kind[24];
    CodexRevolveSectionEntity *entity;

    if (profile == NULL || !CodexJsonLineExtractQuoted(object_text, "\"kind\"", kind, sizeof(kind)))
    {
        return PRO_TK_BAD_INPUTS;
    }
    if (profile->entity_count >= (int)(sizeof(profile->entities) / sizeof(profile->entities[0])))
    {
        return PRO_TK_OUT_OF_MEMORY;
    }

    entity = &profile->entities[profile->entity_count];
    memset(entity, 0, sizeof(*entity));
    {
        double projection_value = 0.0;
        if (CodexJsonLineExtractDouble(object_text, "\"projection\"", &projection_value))
        {
            entity->projection = (projection_value >= 1.0) ? 1 : 0;
        }
    }

    if (_stricmp(kind, "line") == 0 || _stricmp(kind, "centerline") == 0)
    {
        if (!CodexJsonLineExtractDouble(object_text, "\"x1\"", &entity->x1) ||
            !CodexJsonLineExtractDouble(object_text, "\"y1\"", &entity->y1) ||
            !CodexJsonLineExtractDouble(object_text, "\"x2\"", &entity->x2) ||
            !CodexJsonLineExtractDouble(object_text, "\"y2\"", &entity->y2))
        {
            return PRO_TK_BAD_INPUTS;
        }
        entity->kind = (_stricmp(kind, "centerline") == 0)
            ? CODEX_REVOLVE_ENTITY_CENTERLINE
            : CODEX_REVOLVE_ENTITY_LINE;
    }
    else if (_stricmp(kind, "arc") == 0)
    {
        if (!CodexJsonLineExtractDouble(object_text, "\"center_x\"", &entity->center_x) ||
            !CodexJsonLineExtractDouble(object_text, "\"center_y\"", &entity->center_y) ||
            !CodexJsonLineExtractDouble(object_text, "\"radius\"", &entity->radius) ||
            !CodexJsonLineExtractDouble(object_text, "\"start_angle\"", &entity->start_angle) ||
            !CodexJsonLineExtractDouble(object_text, "\"end_angle\"", &entity->end_angle))
        {
            return PRO_TK_BAD_INPUTS;
        }
        entity->kind = CODEX_REVOLVE_ENTITY_ARC;
    }
    else
    {
        return PRO_TK_UNSUPPORTED;
    }

    ++profile->entity_count;
    return PRO_TK_NO_ERROR;
}

static ProError CodexLoadRevolveSectionJsonFromFile(const char *file_path, char *debug_log, size_t debug_log_size)
{
    FILE *file = NULL;
    char *json_text = NULL;
    long file_size = 0;
    char version[32] = "";
    char units[16] = "";
    const char *entities_array;
    ProError status = PRO_TK_NO_ERROR;
    CodexRevolveSectionProfile profile;

    memset(&profile, 0, sizeof(profile));
    CodexClearLoadedRevolveSectionJson();

    if (file_path == NULL || file_path[0] == '\0')
    {
        return PRO_TK_BAD_INPUTS;
    }

    file = fopen(file_path, "r");
    if (file == NULL)
    {
        if (debug_log != NULL && debug_log_size > 0)
        {
            snprintf(debug_log, debug_log_size, "revolve_section_open_failed=%s", file_path);
        }
        return PRO_TK_E_NOT_FOUND;
    }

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
        !CodexJsonLineExtractQuoted(json_text, "\"units\"", units, sizeof(units)))
    {
        status = PRO_TK_BAD_INPUTS;
        goto cleanup;
    }
    entities_array = CodexJsonFindKeyValueStart(json_text, "\"entities\"");
    if (entities_array == NULL || *entities_array != '[')
    {
        status = PRO_TK_BAD_INPUTS;
        goto cleanup;
    }

    status = CodexJsonParseObjectArray(entities_array, CodexParseRevolveSectionEntityObject, &profile);
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    if (strcmp(version, "revolve-section.v1") != 0 || strcmp(units, "mm") != 0 || profile.entity_count <= 0)
    {
        status = PRO_TK_BAD_INPUTS;
        goto cleanup;
    }

    g_codex_revolve_section_profile = profile;
    g_codex_revolve_section_loaded = 1;
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(debug_log, debug_log_size, "revolve_section_loaded=1;entities=%d", profile.entity_count);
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
    if (status != PRO_TK_NO_ERROR)
    {
        CodexClearLoadedRevolveSectionJson();
        if (debug_log != NULL && debug_log_size > 0)
        {
            snprintf(
                debug_log,
                debug_log_size,
                "revolve_section_load_failed=%d(%s);version=%s;units=%s;entities=%d",
                status,
                CodexErrorLabel(status),
                version[0] != '\0' ? version : "(missing)",
                units[0] != '\0' ? units : "(missing)",
                profile.entity_count);
        }
    }
    return status;
}

static ProError CodexPopulateRevolveSectionJsonSection(ProSection section, double unused_primary, double unused_secondary)
{
    char last_step[128] = "";
    int i;

    (void)unused_primary;
    (void)unused_secondary;

    if (section == NULL || !g_codex_revolve_section_loaded)
    {
        return PRO_TK_BAD_CONTEXT;
    }

    for (i = 0; i < g_codex_revolve_section_profile.entity_count; ++i)
    {
        const CodexRevolveSectionEntity *entity = &g_codex_revolve_section_profile.entities[i];
        int entity_id = -1;
        ProError status = PRO_TK_NO_ERROR;

        if (entity->projection == 1)
        {
            continue;
        }

        if (entity->kind == CODEX_REVOLVE_ENTITY_LINE || entity->kind == CODEX_REVOLVE_ENTITY_CENTERLINE)
        {
            Pro2dLinedef line;
            memset(&line, 0, sizeof(line));
            line.type = (entity->kind == CODEX_REVOLVE_ENTITY_CENTERLINE) ? PRO_2D_CENTER_LINE : PRO_2D_LINE;
            line.end1[0] = entity->x1 + (g_codex_revolve_json_translation_enabled ? g_codex_revolve_json_dx : 0.0);
            line.end1[1] = entity->y1 + (g_codex_revolve_json_translation_enabled ? g_codex_revolve_json_dy : 0.0);
            line.end2[0] = entity->x2 + (g_codex_revolve_json_translation_enabled ? g_codex_revolve_json_dx : 0.0);
            line.end2[1] = entity->y2 + (g_codex_revolve_json_translation_enabled ? g_codex_revolve_json_dy : 0.0);
            status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
        }
        else if (entity->kind == CODEX_REVOLVE_ENTITY_ARC)
        {
            Pro2dArcdef arc;
            memset(&arc, 0, sizeof(arc));
            arc.type = PRO_2D_ARC;
            arc.center[0] = entity->center_x + (g_codex_revolve_json_translation_enabled ? g_codex_revolve_json_dx : 0.0);
            arc.center[1] = entity->center_y + (g_codex_revolve_json_translation_enabled ? g_codex_revolve_json_dy : 0.0);
            arc.radius = entity->radius;
            arc.start_angle = entity->start_angle;
            arc.end_angle = entity->end_angle;
            status = ProSectionEntityAdd(section, (Pro2dEntdef *)&arc, &entity_id);
        }
        else
        {
            return PRO_TK_NOT_IMPLEMENTED;
        }

        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }
    }

    return CodexFinalizeSectionWithTrace("revolve_json", section, last_step, sizeof(last_step));
}

static ProError CodexBuildRevolveSectionJsonSection(ProSection *section, double unused_primary, double unused_secondary)
{
    ProError status = ProSection2DAlloc(section);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = CodexPopulateRevolveSectionJsonSection(*section, unused_primary, unused_secondary);
    if (status != PRO_TK_NO_ERROR)
    {
        ProSectionFree(section);
    }
    return status;
}

typedef enum CodexHelicalSweepEntityKind
{
    CODEX_HLSWP_ENTITY_LINE = 1,
    CODEX_HLSWP_ENTITY_CENTERLINE = 2,
    CODEX_HLSWP_ENTITY_ARC = 3
} CodexHelicalSweepEntityKind;

typedef struct CodexHelicalSweepEntity
{
    CodexHelicalSweepEntityKind kind;
    double x1;
    double y1;
    double x2;
    double y2;
    double center_x;
    double center_y;
    double radius;
    double start_angle;
    double end_angle;
    int projection;
} CodexHelicalSweepEntity;

typedef struct CodexHelicalSweepSection
{
    CodexHelicalSweepEntity entities[32];
    int entity_count;
    int shape;
} CodexHelicalSweepSection;

typedef struct CodexHelicalSweepProfile
{
    double pitch;
    char feature_form[32];
    char remove_material[32];
    char reference[64];
    char orient_reference[64];
    char axis_reference[512];
    int axis_reference_id;
    CodexHelicalSweepSection path_section;
    CodexHelicalSweepSection profile_section;
} CodexHelicalSweepProfile;

static CodexHelicalSweepProfile g_codex_helical_sweep_profile;
static int g_codex_helical_sweep_loaded = 0;
static CodexRevolveSectionProfile g_codex_helical_path_section_profile;
static int g_codex_helical_path_section_loaded = 0;
static CodexRevolveSectionProfile g_codex_helical_profile_section_profile;
static int g_codex_helical_profile_section_loaded = 0;

static void CodexClearLoadedHelicalSweepJson(void)
{
    memset(&g_codex_helical_sweep_profile, 0, sizeof(g_codex_helical_sweep_profile));
    g_codex_helical_sweep_loaded = 0;
}

static void CodexClearLoadedHelicalSeedSketchJson(void)
{
    memset(&g_codex_helical_path_section_profile, 0, sizeof(g_codex_helical_path_section_profile));
    memset(&g_codex_helical_profile_section_profile, 0, sizeof(g_codex_helical_profile_section_profile));
    g_codex_helical_path_section_loaded = 0;
    g_codex_helical_profile_section_loaded = 0;
    CodexClearLoadedProfileJson();
}

typedef struct CodexHelicalSweepParseContext
{
    CodexHelicalSweepSection *section;
    int skip_projected;
} CodexHelicalSweepParseContext;

static ProError CodexParseHelicalSweepEntityObject(const char *object_text, void *app_data)
{
    CodexHelicalSweepParseContext *context = (CodexHelicalSweepParseContext *)app_data;
    CodexHelicalSweepEntity *entity;
    char kind[24];
    double projection_value = 0.0;

    if (context == NULL || context->section == NULL || !CodexJsonLineExtractQuoted(object_text, "\"kind\"", kind, sizeof(kind)))
    {
        return PRO_TK_BAD_INPUTS;
    }

    if (CodexJsonLineExtractDouble(object_text, "\"projection\"", &projection_value) && context->skip_projected && projection_value >= 1.0)
    {
        return PRO_TK_NO_ERROR;
    }

    if (context->section->entity_count >= (int)(sizeof(context->section->entities) / sizeof(context->section->entities[0])))
    {
        return PRO_TK_OUT_OF_MEMORY;
    }

    entity = &context->section->entities[context->section->entity_count];
    memset(entity, 0, sizeof(*entity));
    entity->projection = (int)projection_value;

    if (_stricmp(kind, "line") == 0 || _stricmp(kind, "centerline") == 0)
    {
        if (!CodexJsonLineExtractDouble(object_text, "\"x1\"", &entity->x1) ||
            !CodexJsonLineExtractDouble(object_text, "\"y1\"", &entity->y1) ||
            !CodexJsonLineExtractDouble(object_text, "\"x2\"", &entity->x2) ||
            !CodexJsonLineExtractDouble(object_text, "\"y2\"", &entity->y2))
        {
            return PRO_TK_BAD_INPUTS;
        }
        entity->kind = (_stricmp(kind, "centerline") == 0)
            ? CODEX_HLSWP_ENTITY_CENTERLINE
            : CODEX_HLSWP_ENTITY_LINE;
    }
    else if (_stricmp(kind, "arc") == 0)
    {
        if (!CodexJsonLineExtractDouble(object_text, "\"center_x\"", &entity->center_x) ||
            !CodexJsonLineExtractDouble(object_text, "\"center_y\"", &entity->center_y) ||
            !CodexJsonLineExtractDouble(object_text, "\"radius\"", &entity->radius) ||
            !CodexJsonLineExtractDouble(object_text, "\"start_angle\"", &entity->start_angle) ||
            !CodexJsonLineExtractDouble(object_text, "\"end_angle\"", &entity->end_angle))
        {
            return PRO_TK_BAD_INPUTS;
        }
        entity->kind = CODEX_HLSWP_ENTITY_ARC;
    }
    else
    {
        return PRO_TK_UNSUPPORTED;
    }

    ++context->section->entity_count;
    return PRO_TK_NO_ERROR;
}

static ProError CodexLoadHelicalSweepSectionJson(
    const char *json_text,
    const char *section_key,
    CodexHelicalSweepSection *section,
    int skip_projected)
{
    const char *section_start;
    const char *section_end;
    char *section_text = NULL;
    const char *shape_value;
    const char *entities_array;
    char *end_ptr = NULL;
    ProError status;
    CodexHelicalSweepParseContext context;

    if (json_text == NULL || section_key == NULL || section == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    memset(section, 0, sizeof(*section));
    section_start = CodexJsonFindKeyValueStart(json_text, section_key);
    if (section_start == NULL || *section_start != '{')
    {
        return PRO_TK_BAD_INPUTS;
    }

    section_end = CodexJsonFindMatchingBracket(section_start, '{', '}');
    if (section_end == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    section_text = CodexJsonDupRange(section_start, section_end + 1);
    if (section_text == NULL)
    {
        return PRO_TK_OUT_OF_MEMORY;
    }

    shape_value = CodexJsonFindKeyValueStart(section_text, "\"shape\"");
    if (shape_value == NULL)
    {
        free(section_text);
        return PRO_TK_BAD_INPUTS;
    }
    section->shape = (int)strtol(shape_value, &end_ptr, 10);
    if (end_ptr == shape_value)
    {
        free(section_text);
        return PRO_TK_BAD_INPUTS;
    }

    entities_array = CodexJsonFindKeyValueStart(section_text, "\"entities\"");
    if (entities_array == NULL || *entities_array != '[')
    {
        free(section_text);
        return PRO_TK_BAD_INPUTS;
    }

    memset(&context, 0, sizeof(context));
    context.section = section;
    context.skip_projected = skip_projected;
    status = CodexJsonParseObjectArray(entities_array, CodexParseHelicalSweepEntityObject, &context);
    free(section_text);
    return status;
}

static int CodexExtractXmlReferenceId(const char *json_text, const char *key, int *id_out)
{
    const char *value_start;
    const char *id_tag;
    const char *gt;
    char *end_ptr = NULL;
    long parsed_id;

    if (json_text == NULL || key == NULL || id_out == NULL)
    {
        return 0;
    }

    value_start = CodexJsonFindKeyValueStart(json_text, key);
    if (value_start == NULL)
    {
        return 0;
    }

    id_tag = strstr(value_start, "PRO_XML_REFERENCE_ID");
    if (id_tag == NULL)
    {
        return 0;
    }
    gt = strchr(id_tag, '>');
    if (gt == NULL)
    {
        return 0;
    }
    ++gt;
    parsed_id = strtol(gt, &end_ptr, 10);
    if (end_ptr == gt)
    {
        return 0;
    }
    *id_out = (int)parsed_id;
    return 1;
}

static ProError CodexLoadHelicalSweepJsonFromFile(const char *file_path, char *debug_log, size_t debug_log_size)
{
    FILE *file = NULL;
    char *json_text = NULL;
    long file_size = 0;
    char version[32] = "";
    char units[16] = "";
    CodexHelicalSweepProfile profile;
    ProError status = PRO_TK_NO_ERROR;

    memset(&profile, 0, sizeof(profile));
    CodexClearLoadedHelicalSweepJson();

    if (file_path == NULL || file_path[0] == '\0')
    {
        return PRO_TK_BAD_INPUTS;
    }

    file = fopen(file_path, "r");
    if (file == NULL)
    {
        if (debug_log != NULL && debug_log_size > 0)
        {
            snprintf(debug_log, debug_log_size, "helical_sweep_open_failed=%s", file_path);
        }
        return PRO_TK_E_NOT_FOUND;
    }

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
        !CodexJsonLineExtractDouble(json_text, "\"pitch\"", &profile.pitch) ||
        !CodexJsonLineExtractQuoted(json_text, "\"feature_form\"", profile.feature_form, sizeof(profile.feature_form)) ||
        !CodexJsonLineExtractQuoted(json_text, "\"remove_material\"", profile.remove_material, sizeof(profile.remove_material)) ||
        !CodexJsonLineExtractQuoted(json_text, "\"reference\"", profile.reference, sizeof(profile.reference)) ||
        !CodexJsonLineExtractQuoted(json_text, "\"orient_reference\"", profile.orient_reference, sizeof(profile.orient_reference)))
    {
        status = PRO_TK_BAD_INPUTS;
        goto cleanup;
    }

    CodexJsonLineExtractQuoted(json_text, "\"axis_reference\"", profile.axis_reference, sizeof(profile.axis_reference));
    profile.axis_reference_id = -1;
    CodexExtractXmlReferenceId(json_text, "\"axis_reference\"", &profile.axis_reference_id);

    status = CodexLoadHelicalSweepSectionJson(json_text, "\"path_section\"", &profile.path_section, 0);
    if (status == PRO_TK_NO_ERROR)
    {
        status = CodexLoadHelicalSweepSectionJson(json_text, "\"profile_section\"", &profile.profile_section, 1);
    }
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }

    if (strcmp(version, "helical-sweep-cut.v1") != 0 ||
        strcmp(units, "mm") != 0 ||
        profile.pitch <= 0.0 ||
        profile.path_section.entity_count <= 0 ||
        profile.profile_section.entity_count <= 0)
    {
        status = PRO_TK_BAD_INPUTS;
        goto cleanup;
    }

    g_codex_helical_sweep_profile = profile;
    g_codex_helical_sweep_loaded = 1;
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(
            debug_log,
            debug_log_size,
            "helical_sweep_loaded=1;pitch=%.3f;path_entities=%d;profile_entities=%d;axis_id=%d",
            profile.pitch,
            profile.path_section.entity_count,
            profile.profile_section.entity_count,
            profile.axis_reference_id);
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
    if (status != PRO_TK_NO_ERROR)
    {
        CodexClearLoadedHelicalSweepJson();
        if (debug_log != NULL && debug_log_size > 0)
        {
            snprintf(
                debug_log,
                debug_log_size,
                "helical_sweep_load_failed=%d(%s);version=%s;units=%s;pitch=%.3f;path=%d;profile=%d",
                status,
                CodexErrorLabel(status),
                version[0] != '\0' ? version : "(missing)",
                units[0] != '\0' ? units : "(missing)",
                profile.pitch,
                profile.path_section.entity_count,
                profile.profile_section.entity_count);
        }
    }
    return status;
}

static ProError CodexLoadHelicalSeedSketchProfilesFromFiles(
    const char *path_json_file,
    const char *profile_json_file,
    char *debug_log,
    size_t debug_log_size)
{
    ProError status = PRO_TK_NO_ERROR;
    char path_debug[512] = "";
    char profile_debug[512] = "";

    CodexClearLoadedHelicalSeedSketchJson();

    if (path_json_file == NULL || path_json_file[0] == '\0')
    {
        return PRO_TK_BAD_INPUTS;
    }

    status = CodexLoadRevolveSectionJsonFromFile(path_json_file, path_debug, sizeof(path_debug));
    if (status != PRO_TK_NO_ERROR)
    {
        goto cleanup;
    }
    g_codex_helical_path_section_profile = g_codex_revolve_section_profile;
    g_codex_helical_path_section_loaded = g_codex_revolve_section_loaded;
    CodexClearLoadedRevolveSectionJson();

    if (profile_json_file != NULL && profile_json_file[0] != '\0')
    {
        status = CodexLoadRevolveSectionJsonFromFile(profile_json_file, profile_debug, sizeof(profile_debug));
        if (status != PRO_TK_NO_ERROR)
        {
            goto cleanup;
        }
        g_codex_helical_profile_section_profile = g_codex_revolve_section_profile;
        g_codex_helical_profile_section_loaded = g_codex_revolve_section_loaded;
        CodexClearLoadedRevolveSectionJson();
    }

    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(
            debug_log,
            debug_log_size,
            "path=[%s]; profile=[%s]",
            path_debug[0] != '\0' ? path_debug : "helical_path_load_ok",
            profile_debug[0] != '\0' ? profile_debug : ((profile_json_file != NULL && profile_json_file[0] != '\0') ? "helical_profile_load_ok" : "helical_profile_skipped"));
    }
    return PRO_TK_NO_ERROR;

cleanup:
    CodexClearLoadedHelicalSeedSketchJson();
    if (debug_log != NULL && debug_log_size > 0)
    {
        snprintf(
            debug_log,
            debug_log_size,
            "helical_seed_load_failed=%d(%s);path=%s;profile=%s",
            status,
            CodexErrorLabel(status),
            path_json_file != NULL ? path_json_file : "(missing)",
            (profile_json_file != NULL && profile_json_file[0] != '\0') ? profile_json_file : "(skipped)");
    }
    CodexClearLoadedRevolveSectionJson();
    return status;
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

static ProError CodexPopulateHelicalSectionCommon(
    ProSection section,
    const CodexHelicalSweepSection *source_section,
    const char *stage_prefix)
{
    ProError status = PRO_TK_NO_ERROR;
    int entity_index;
    char stage_name[64];

    if (section == NULL || source_section == NULL || stage_prefix == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    for (entity_index = 0; entity_index < source_section->entity_count && status == PRO_TK_NO_ERROR; ++entity_index)
    {
        const CodexHelicalSweepEntity *entity = &source_section->entities[entity_index];
        int entity_id = -1;

        if (entity->kind == CODEX_HLSWP_ENTITY_LINE || entity->kind == CODEX_HLSWP_ENTITY_CENTERLINE)
        {
            Pro2dLinedef line;
            memset(&line, 0, sizeof(line));
            line.type = (entity->kind == CODEX_HLSWP_ENTITY_CENTERLINE) ? PRO_2D_CENTER_LINE : PRO_2D_LINE;
            line.end1[0] = entity->x1;
            line.end1[1] = entity->y1;
            line.end2[0] = entity->x2;
            line.end2[1] = entity->y2;
            status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
        }
        else if (entity->kind == CODEX_HLSWP_ENTITY_ARC)
        {
            Pro2dArcdef arc;
            memset(&arc, 0, sizeof(arc));
            arc.type = PRO_2D_ARC;
            arc.center[0] = entity->center_x;
            arc.center[1] = entity->center_y;
            arc.radius = entity->radius;
            arc.start_angle = entity->start_angle;
            arc.end_angle = entity->end_angle;
            status = ProSectionEntityAdd(section, (Pro2dEntdef *)&arc, &entity_id);
        }
        else
        {
            status = PRO_TK_UNSUPPORTED;
        }
    }

    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    snprintf(stage_name, sizeof(stage_name), "%s_common", stage_prefix);
    return CodexFinalizeSectionWithTrace(stage_name, section, (char *)stage_name, sizeof(stage_name));
}

static void CodexMapHelicalPathSeedPointZY(double in_x, double in_y, double *out_x, double *out_y)
{
    if (out_x != NULL) *out_x = in_y;
    if (out_y != NULL) *out_y = in_x;
}

#include "codex_open_path_sketch.inc"

static ProError CodexPopulateHelicalPathSection(ProSection section, double unused_primary, double unused_secondary)
{
    ProError status = PRO_TK_NO_ERROR;
    int entity_index;
    char stage_name[64];
    CodexOpenPathSeedData seed;

    (void)unused_primary;
    (void)unused_secondary;

    if (section == NULL || !g_codex_helical_sweep_loaded)
    {
        return PRO_TK_BAD_CONTEXT;
    }

    CodexOpenPathSeedDataInit(&seed);

    for (entity_index = 0; entity_index < g_codex_helical_sweep_profile.path_section.entity_count && status == PRO_TK_NO_ERROR; ++entity_index)
    {
        const CodexHelicalSweepEntity *entity = &g_codex_helical_sweep_profile.path_section.entities[entity_index];
        int entity_id = -1;

        if (entity->projection == 1)
        {
            continue;
        }

        if (entity->kind == CODEX_HLSWP_ENTITY_LINE || entity->kind == CODEX_HLSWP_ENTITY_CENTERLINE)
        {
            Pro2dLinedef line;
            memset(&line, 0, sizeof(line));
            line.type = (entity->kind == CODEX_HLSWP_ENTITY_CENTERLINE) ? PRO_2D_CENTER_LINE : PRO_2D_LINE;
            CodexMapHelicalPathSeedPointZY(entity->x1, entity->y1, &line.end1[0], &line.end1[1]);
            CodexMapHelicalPathSeedPointZY(entity->x2, entity->y2, &line.end2[0], &line.end2[1]);
            status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
            if (status == PRO_TK_NO_ERROR)
            {
                CodexOpenPathSeedDataAddLine(&seed, entity_id, entity->x1, entity->y1, entity->x2, entity->y2);
            }
        }
        else if (entity->kind == CODEX_HLSWP_ENTITY_ARC)
        {
            Pro2dArcdef arc;
            memset(&arc, 0, sizeof(arc));
            arc.type = PRO_2D_ARC;
            CodexMapHelicalPathSeedPointZY(entity->center_x, entity->center_y, &arc.center[0], &arc.center[1]);
            arc.radius = entity->radius;
            arc.start_angle = entity->start_angle;
            arc.end_angle = entity->end_angle;
            status = ProSectionEntityAdd(section, (Pro2dEntdef *)&arc, &entity_id);
            if (status == PRO_TK_NO_ERROR)
            {
                CodexOpenPathSeedDataAddArc(&seed, entity_id, entity->center_x, entity->center_y, entity->radius);
            }
        }
        else
        {
            status = PRO_TK_UNSUPPORTED;
        }
    }

    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    if (seed.first_line_id >= 0 && seed.first_arc_id >= 0)
    {
        status = CodexAddOpenPathLocationDimensions(section, &seed, "helical_path_seed");
        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }
    }

    snprintf(stage_name, sizeof(stage_name), "%s_common", "helical_path_seed_zy");
    return CodexFinalizeOpenPathSectionWithTrace(stage_name, section, (char *)stage_name, sizeof(stage_name));
}

static ProError CodexBuildHelicalPathSection(ProSection *section, double unused_primary, double unused_secondary)
{
    ProError status = ProSection2DAlloc(section);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    status = CodexPopulateHelicalPathSection(*section, unused_primary, unused_secondary);
    if (status != PRO_TK_NO_ERROR)
    {
        ProSectionFree(section);
    }
    return status;
}

static ProError CodexPopulateHelicalProfileSection(ProSection section, double unused_primary, double unused_secondary)
{
    (void)unused_primary;
    (void)unused_secondary;
    return CodexPopulateHelicalSectionCommon(section, &g_codex_helical_sweep_profile.profile_section, "helical_profile_seed");
}

static ProError CodexBuildHelicalProfileSection(ProSection *section, double unused_primary, double unused_secondary)
{
    ProError status = ProSection2DAlloc(section);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    status = CodexPopulateHelicalProfileSection(*section, unused_primary, unused_secondary);
    if (status != PRO_TK_NO_ERROR)
    {
        ProSectionFree(section);
    }
    return status;
}

static ProError CodexPopulateRevolveSectionProfileDirect(
    ProSection section,
    const CodexRevolveSectionProfile *source_section,
    const char *stage_prefix,
    int allow_open)
{
    ProError status = PRO_TK_NO_ERROR;
    int entity_index;
    char stage_name[64];
    double x_shift = (allow_open && g_codex_open_path_translation_enabled) ? g_codex_open_path_dx : 0.0;
    double y_shift = (allow_open && g_codex_open_path_translation_enabled) ? g_codex_open_path_dy : 0.0;

    if (section == NULL || source_section == NULL || stage_prefix == NULL)
    {
        return PRO_TK_BAD_INPUTS;
    }

    if (allow_open)
    {
        return CodexPopulateOpenPathSectionOfficial(
            section,
            source_section,
            stage_prefix,
            x_shift,
            y_shift,
            0,
            stage_name,
            sizeof(stage_name));
    }

    for (entity_index = 0; entity_index < source_section->entity_count && status == PRO_TK_NO_ERROR; ++entity_index)
    {
        const CodexRevolveSectionEntity *entity = &source_section->entities[entity_index];
        int entity_id = -1;

        if (strcmp(stage_prefix, "helical_profile_seed_split") == 0 && entity->projection == 1)
        {
            continue;
        }

        if (entity->kind == CODEX_REVOLVE_ENTITY_LINE || entity->kind == CODEX_REVOLVE_ENTITY_CENTERLINE)
        {
            Pro2dLinedef line;
            memset(&line, 0, sizeof(line));
            line.type = (entity->kind == CODEX_REVOLVE_ENTITY_CENTERLINE) ? PRO_2D_CENTER_LINE : PRO_2D_LINE;
            line.end1[0] = entity->x1 + x_shift;
            line.end1[1] = entity->y1 + y_shift;
            line.end2[0] = entity->x2 + x_shift;
            line.end2[1] = entity->y2 + y_shift;
            status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
        }
        else if (entity->kind == CODEX_REVOLVE_ENTITY_ARC)
        {
            Pro2dArcdef arc;
            memset(&arc, 0, sizeof(arc));
            arc.type = PRO_2D_ARC;
            arc.center[0] = entity->center_x + x_shift;
            arc.center[1] = entity->center_y + y_shift;
            arc.radius = entity->radius;
            arc.start_angle = entity->start_angle;
            arc.end_angle = entity->end_angle;
            status = ProSectionEntityAdd(section, (Pro2dEntdef *)&arc, &entity_id);
        }
        else
        {
            status = PRO_TK_NOT_IMPLEMENTED;
        }

        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }
    }

    snprintf(stage_name, sizeof(stage_name), "%s_common", stage_prefix);
    return CodexFinalizeSectionWithTrace(stage_name, section, (char *)stage_name, sizeof(stage_name));
}

static ProError CodexFinalizeHelicalProfileNativeSketchWithTrace(
    const char *stage_prefix,
    ProSection section,
    int horiz_ref_id,
    int vert_ref_id,
    int first_line_id,
    double first_start_x,
    double first_start_y,
    double first_line_length,
    char *last_step,
    size_t last_step_size)
{
    ProError status;
    ProWSecerror sec_errors = NULL;
    ProSectionShape shape = PRO_SECSHAPE_EMPTY;
    Pro2dPnt dim_point;
    int dim_id = -1;
    char stage_name[96];
    char detail_line[192];

    if (section == NULL || first_line_id < 0)
    {
        return PRO_TK_BAD_INPUTS;
    }

    if (horiz_ref_id >= 0)
    {
        int dims[2];
        ProSectionPointType types[2];
        dims[0] = horiz_ref_id;
        dims[1] = first_line_id;
        types[0] = PRO_ENT_CENTER;
        types[1] = PRO_ENT_START;
        dim_point[0] = first_start_x / 2.0;
        dim_point[1] = first_start_y;
        status = ProSecdimCreate(section, dims, types, 2, PRO_TK_DIM_PNT_PNT_HORIZ, dim_point, &dim_id);
        CodexDebugStepStatusLine("helical_profile_add_start_coord_horiz_dim", status, last_step, last_step_size);
        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }
    }

    if (vert_ref_id >= 0)
    {
        int dims[2];
        ProSectionPointType types[2];
        dims[0] = vert_ref_id;
        dims[1] = first_line_id;
        types[0] = PRO_ENT_CENTER;
        types[1] = PRO_ENT_START;
        dim_point[0] = first_start_x;
        dim_point[1] = first_start_y / 2.0;
        status = ProSecdimCreate(section, dims, types, 2, PRO_TK_DIM_PNT_PNT_VERT, dim_point, &dim_id);
        CodexDebugStepStatusLine("helical_profile_add_start_coord_vert_dim", status, last_step, last_step_size);
        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }
    }

    {
        int dims[1];
        ProSectionPointType types[1];
        dims[0] = first_line_id;
        types[0] = PRO_ENT_WHOLE;
        dim_point[0] = first_start_x;
        dim_point[1] = first_start_y;
        status = ProSecdimCreate(section, dims, types, 1, PRO_TK_DIM_LINE, dim_point, &dim_id);
        CodexDebugStepStatusLine("helical_profile_add_line_length_dim", status, last_step, last_step_size);
        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }
        status = ProSecdimValueSet(section, dim_id, first_line_length);
        CodexDebugStepStatusLine("helical_profile_set_line_length_dim_value", status, last_step, last_step_size);
        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }
    }

    snprintf(stage_name, sizeof(stage_name), "%s_set_section_epsilon", stage_prefix);
    status = ProSectionEpsilonSet(section, 1.0e-5);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    status = ProSecerrorAlloc(&sec_errors);
    snprintf(stage_name, sizeof(stage_name), "%s_alloc_sec_errors", stage_prefix);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    snprintf(stage_name, sizeof(stage_name), "%s_autodim_section", stage_prefix);
    status = ProSectionAutodim(section, &sec_errors);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexLogSectionErrors(stage_prefix, "autodim", sec_errors);
        ProSecerrorFree(&sec_errors);
        return status;
    }
    ProSecerrorFree(&sec_errors);
    sec_errors = NULL;

    status = ProSecerrorAlloc(&sec_errors);
    snprintf(stage_name, sizeof(stage_name), "%s_realloc_sec_errors", stage_prefix);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    snprintf(stage_name, sizeof(stage_name), "%s_regenerate_section", stage_prefix);
    status = ProSectionRegenerate(section, &sec_errors);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexLogSectionErrors(stage_prefix, "regenerate", sec_errors);
        ProSecerrorFree(&sec_errors);
        return status;
    }
    ProSecerrorFree(&sec_errors);

    status = ProSectionShapeGet(section, &shape);
    snprintf(stage_name, sizeof(stage_name), "%s_validate_shape", stage_prefix);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    snprintf(detail_line, sizeof(detail_line), "%s_validate_shape_result=%d", stage_prefix, (int)shape);
    CodexAppendDebugFile(detail_line);
    if (shape != PRO_SECSHAPE_1_CLOSED_LOOP)
    {
        return PRO_TK_GENERAL_ERROR;
    }
    return PRO_TK_NO_ERROR;
}

static ProError CodexBuildHelicalPathSectionFromSplitJson(ProSection *section, double unused_primary, double unused_secondary)
{
    ProError status = ProSection2DAlloc(section);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    if (!g_codex_helical_path_section_loaded)
    {
        ProSectionFree(section);
        return PRO_TK_BAD_CONTEXT;
    }
    status = CodexPopulateRevolveSectionProfileDirect(*section, &g_codex_helical_path_section_profile, "helical_path_seed_split", 1);
    if (status != PRO_TK_NO_ERROR)
    {
        ProSectionFree(section);
    }
    return status;
}

static ProError CodexPopulateHelicalPathSectionFromSplitJson(ProSection section, double unused_primary, double unused_secondary)
{
    (void)unused_primary;
    (void)unused_secondary;
    if (!g_codex_helical_path_section_loaded)
    {
        return PRO_TK_BAD_CONTEXT;
    }
    return CodexPopulateRevolveSectionProfileDirect(section, &g_codex_helical_path_section_profile, "helical_path_seed_split", 1);
}

static ProError CodexBuildHelicalProfileSectionFromSplitJson(ProSection *section, double unused_primary, double unused_secondary)
{
    ProError status = ProSection2DAlloc(section);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }
    if (!g_codex_helical_profile_section_loaded)
    {
        ProSectionFree(section);
        return PRO_TK_BAD_CONTEXT;
    }
    status = CodexPopulateRevolveSectionProfileDirect(*section, &g_codex_helical_profile_section_profile, "helical_profile_seed_split", 0);
    if (status != PRO_TK_NO_ERROR)
    {
        ProSectionFree(section);
    }
    return status;
}

static ProError CodexPopulateHelicalProfileSectionFromSplitJson(ProSection section, double unused_primary, double unused_secondary)
{
    ProError status = PRO_TK_NO_ERROR;
    int entity_index;
    int horiz_ref_id = -1;
    int vert_ref_id = -1;
    int first_line_id = -1;
    double first_start_x = 0.0;
    double first_start_y = 0.0;
    double first_line_length = 0.0;
    char stage_name[64];

    (void)unused_primary;
    (void)unused_secondary;
    if (!g_codex_helical_profile_section_loaded)
    {
        return PRO_TK_BAD_CONTEXT;
    }

    if (g_codex_closed_profile_projection_context_enabled)
    {
        horiz_ref_id = g_codex_closed_profile_projected_ref_ids[0];
        vert_ref_id = g_codex_closed_profile_projected_ref_ids[1];
    }

    for (entity_index = 0; entity_index < g_codex_helical_profile_section_profile.entity_count && status == PRO_TK_NO_ERROR; ++entity_index)
    {
        const CodexRevolveSectionEntity *entity = &g_codex_helical_profile_section_profile.entities[entity_index];
        int entity_id = -1;

        if (entity->projection == 1)
        {
            continue;
        }

        if (entity->kind == CODEX_REVOLVE_ENTITY_LINE || entity->kind == CODEX_REVOLVE_ENTITY_CENTERLINE)
        {
            Pro2dLinedef line;
            memset(&line, 0, sizeof(line));
            line.type = (entity->kind == CODEX_REVOLVE_ENTITY_CENTERLINE) ? PRO_2D_CENTER_LINE : PRO_2D_LINE;
            line.end1[0] = entity->x1;
            line.end1[1] = entity->y1;
            line.end2[0] = entity->x2;
            line.end2[1] = entity->y2;
            status = ProSectionEntityAdd(section, (Pro2dEntdef *)&line, &entity_id);
            if (status == PRO_TK_NO_ERROR && entity->kind == CODEX_REVOLVE_ENTITY_CENTERLINE)
            {
                if (horiz_ref_id < 0 && fabs(entity->y1 - entity->y2) <= 1.0e-6)
                {
                    horiz_ref_id = entity_id;
                }
                if (vert_ref_id < 0 && fabs(entity->x1 - entity->x2) <= 1.0e-6)
                {
                    vert_ref_id = entity_id;
                }
            }
            if (status == PRO_TK_NO_ERROR && entity->kind == CODEX_REVOLVE_ENTITY_LINE && first_line_id < 0)
            {
                first_line_id = entity_id;
                first_start_x = entity->x1;
                first_start_y = entity->y1;
                first_line_length = sqrt((entity->x2 - entity->x1) * (entity->x2 - entity->x1) +
                                         (entity->y2 - entity->y1) * (entity->y2 - entity->y1));
            }
        }
        else if (entity->kind == CODEX_REVOLVE_ENTITY_ARC)
        {
            Pro2dArcdef arc;
            memset(&arc, 0, sizeof(arc));
            arc.type = PRO_2D_ARC;
            arc.center[0] = entity->center_x;
            arc.center[1] = entity->center_y;
            arc.radius = entity->radius;
            arc.start_angle = entity->start_angle;
            arc.end_angle = entity->end_angle;
            status = ProSectionEntityAdd(section, (Pro2dEntdef *)&arc, &entity_id);
        }
        else
        {
            status = PRO_TK_NOT_IMPLEMENTED;
        }
        if (status != PRO_TK_NO_ERROR)
        {
            return status;
        }
    }

    snprintf(stage_name, sizeof(stage_name), "%s_native", "helical_profile_seed_split");
    return CodexFinalizeHelicalProfileNativeSketchWithTrace(
        stage_name,
        section,
        horiz_ref_id,
        vert_ref_id,
        first_line_id,
        first_start_x,
        first_start_y,
        first_line_length,
        stage_name,
        sizeof(stage_name));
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
    ProSectionShape pre_shape = PRO_SECSHAPE_EMPTY;
    ProIntlist entity_ids = NULL;
    int entity_count = 0;
    int entity_list_index = 0;
    char last_step[96] = "";
    char detail_line[192];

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

    status = ProSectionEpsilonSet(section, strcmp(stage_prefix, "profile_json") == 0 ? 1.0e-5 : 0.1);
    if (status != PRO_TK_NO_ERROR)
    {
        return status;
    }

    if (strcmp(stage_prefix, "profile_json") == 0)
    {
        status = ProSectionEntityIdsGet(section, &entity_ids, &entity_count);
        CodexAppendStageStatus(detail_line, sizeof(detail_line), "profile_json_entity_ids_get", status);
        CodexCheckpointDebug(detail_line);
        if (status == PRO_TK_NO_ERROR)
        {
            snprintf(detail_line, sizeof(detail_line), "profile_json_entity_count=%d", entity_count);
            CodexAppendDebugFile(detail_line);
            for (entity_list_index = 0; entity_list_index < entity_count; ++entity_list_index)
            {
                ProBoolean is_construction = PRO_B_FALSE;
                ProError construction_status = ProSectionEntityIsConstruction(section, entity_ids[entity_list_index], &is_construction);
                snprintf(
                    detail_line,
                    sizeof(detail_line),
                    "profile_json_entity_%d_construction=%d(%s);value=%d",
                    entity_ids[entity_list_index],
                    construction_status,
                    CodexErrorLabel(construction_status),
                    (construction_status == PRO_TK_NO_ERROR && is_construction == PRO_B_TRUE) ? 1 : 0);
                CodexAppendDebugFile(detail_line);
                if (construction_status == PRO_TK_NO_ERROR && is_construction == PRO_B_TRUE)
                {
                    ProError set_status = ProSectionEntityConstructionSet(section, entity_ids[entity_list_index], PRO_B_FALSE);
                    snprintf(
                        detail_line,
                        sizeof(detail_line),
                        "profile_json_entity_%d_force_geometry=%d(%s)",
                        entity_ids[entity_list_index],
                        set_status,
                        CodexErrorLabel(set_status));
                    CodexAppendDebugFile(detail_line);
                }
            }
            ProArrayFree((ProArray *)&entity_ids);
            entity_ids = NULL;
        }

        status = ProSectionShapeGet(section, &pre_shape);
        CodexAppendStageStatus(detail_line, sizeof(detail_line), "profile_json_pre_finalize_shape", status);
        CodexCheckpointDebug(detail_line);
        if (status == PRO_TK_NO_ERROR)
        {
            snprintf(detail_line, sizeof(detail_line), "profile_json_pre_finalize_shape_result=%d", (int)pre_shape);
            CodexAppendDebugFile(detail_line);
        }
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
    status = ProSectionEpsilonSet(section, strcmp(stage_prefix, "profile_json") == 0 ? 1.0e-5 : 0.1);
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

static ProError CodexFinalizeSectionRegenerateOnlyWithTrace(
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
    snprintf(stage_name, sizeof(stage_name), "%s_pre_regen_entities", stage_prefix);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status == PRO_TK_NO_ERROR)
    {
        snprintf(detail_line, sizeof(detail_line), "%s_pre_regen_entity_count=%d", stage_prefix, entity_count);
        CodexAppendDebugFile(detail_line);
    }

    status = ProSectionLocationGet(section, section_location);
    snprintf(stage_name, sizeof(stage_name), "%s_section_location", stage_prefix);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);

    snprintf(stage_name, sizeof(stage_name), "%s_set_section_epsilon", stage_prefix);
    status = ProSectionEpsilonSet(section, strcmp(stage_prefix, "profile_json") == 0 ? 1.0e-5 : 0.1);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        if (entity_ids != NULL) ProArrayFree((ProArray *)&entity_ids);
        return status;
    }

    status = ProSecerrorAlloc(&sec_errors);
    snprintf(stage_name, sizeof(stage_name), "%s_alloc_sec_errors", stage_prefix);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        if (entity_ids != NULL) ProArrayFree((ProArray *)&entity_ids);
        return status;
    }

    CodexAppendDebugFile("profile_json_skip_autodim=1");

    snprintf(stage_name, sizeof(stage_name), "%s_regenerate_section", stage_prefix);
    status = ProSectionRegenerate(section, &sec_errors);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        CodexLogSectionErrors(stage_prefix, "regenerate", sec_errors);
        ProSecerrorFree(&sec_errors);
        if (entity_ids != NULL) ProArrayFree((ProArray *)&entity_ids);
        return status;
    }
    ProSecerrorFree(&sec_errors);

    status = ProSectionShapeGet(section, &shape);
    snprintf(stage_name, sizeof(stage_name), "%s_validate_shape", stage_prefix);
    CodexDebugStepStatusLine(stage_name, status, last_step, last_step_size);
    if (status != PRO_TK_NO_ERROR)
    {
        if (entity_ids != NULL) ProArrayFree((ProArray *)&entity_ids);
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

