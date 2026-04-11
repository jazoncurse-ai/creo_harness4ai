# Creo MCP Server

This folder exposes a small MCP server on top of the existing `CodexToolkitBridge` queue workflow.

## Current MCP Tools

- `create_plane_offset_datum_plane`
- `create_origin_datum_plane`
- `create_equation_curve`
- `create_plane_sketch_extrude`
- `create_plane_sketch_extrude_cut_json`
- `create_primary_round`
- `create_secondary_round`
- `generate_profile_json_from_prompt`
- `create_plane_sketch_extrude_from_prompt`

Each tool writes a canonical action line into:

- `D:\PTC\CodexToolkitBridge\queue\pending_actions.txt`

Queue writes are append-only by default. Multiple MCP/HTTP calls will enqueue multiple action lines in order unless a caller explicitly clears the file outside this layer.

Then the actual Creo execution still happens inside Creo through:

- `Codex -> Execute Pending Job`

## Why This Shape

This MCP layer does not replace the Creo TOOLKIT bridge. It wraps the existing verified queue actions, so:

1. the Creo-side implementation stays the single execution authority
2. MCP is only the tool-call surface
3. later capabilities can be added by extending the tool registry

## Extend Later

Add a new MCP tool in:

- `toolkit_app/mcp/tool-registry.js`

Recommended pattern:

1. keep one canonical queue action per tool
2. reuse `queueSingleAction(...)`
3. only expose actions already validated in Creo
4. if the capability includes sketching, it must obey the mandatory sketch stability rule

## Run

From the repo root:

```powershell
npm run creo:mcp
```

This starts a local stdio MCP server for process-spawned clients.

## HTTP Debug Shell

If you do not want to connect an MCP client yet, start the HTTP shell:

```powershell
npm run creo:http
```

Then use:

- `GET http://127.0.0.1:39123/health`
- `GET http://127.0.0.1:39123/tools`
- `POST http://127.0.0.1:39123/tools/create_plane_offset_datum_plane`
- `POST http://127.0.0.1:39123/tools/create_origin_datum_plane`
- `POST http://127.0.0.1:39123/tools/create_equation_curve`
- `POST http://127.0.0.1:39123/tools/create_plane_sketch_extrude`
- `POST http://127.0.0.1:39123/tools/create_plane_sketch_extrude_cut_json`
- `POST http://127.0.0.1:39123/tools/create_primary_round`
- `POST http://127.0.0.1:39123/tools/create_secondary_round`
- `POST http://127.0.0.1:39123/tools/generate_profile_json_from_prompt`
- `POST http://127.0.0.1:39123/tools/create_plane_sketch_extrude_from_prompt`

Example:

```powershell
Invoke-RestMethod -Method Post -Uri "http://127.0.0.1:39123/tools/create_plane_offset_datum_plane" `
  -ContentType "application/json" `
  -Body '{"reference":"FRONT","offset":6.0}'
```

Equation curve:

```powershell
Invoke-RestMethod -Method Post `
  -Uri "http://127.0.0.1:39123/tools/create_equation_curve" `
  -ContentType "application/json" `
  -Body '{"name":"helix_spine","radius":0.7,"length":4.5,"pitch":0.3,"param_min":0.0,"param_max":1.0}'
```

The HTTP shell still writes the canonical queue action into:

- `D:\PTC\CodexToolkitBridge\queue\pending_actions.txt`

Then run the job inside Creo with:

- `Codex -> Execute Pending Job`

## Round Tool Examples

Primary round:

```powershell
Invoke-RestMethod -Method Post `
  -Uri "http://127.0.0.1:39123/tools/create_primary_round" `
  -ContentType "application/json" `
  -Body '{"radius":3.0}'
```

Secondary round:

```powershell
Invoke-RestMethod -Method Post `
  -Uri "http://127.0.0.1:39123/tools/create_secondary_round" `
  -ContentType "application/json" `
  -Body '{"radius":2.0}'
```

Packaged round rule:

- these tools queue only the canonical round actions
- Creo-side selection still follows the validated official strategy:
  seed edges + tangent-chain continuation
- radius is passed through as the actual requested radius; it is not silently clamped

## LLM Profile Generation

The prompt-to-profile path is now:

1. natural language prompt
2. local `shape_intent` extraction
3. local `shape_contract` derivation
4. LLM generates `shape_contract + brep-2d.v1 profile_json`
5. local validator checks topology and shape contract
6. JSON is saved to disk
7. queue action `create_plane_sketch_extrude_json`
8. Creo executes the queued action

Environment variables:

- `CREO_PROFILE_LLM_API_KEY`
  fallback: `OPENAI_API_KEY`
- `CREO_PROFILE_LLM_MODEL`
- `CREO_PROFILE_LLM_BASE_URL`
  default: `https://api.openai.com/v1`
- `CREO_PROFILE_LLM_API_STYLE`
  supported: `responses`, `chat`
- `CREO_PROFILE_JSON_OUTPUT`
  optional default output file path

Example HTTP call:

```powershell
Invoke-RestMethod -Method Post `
  -Uri "http://127.0.0.1:39123/tools/create_plane_sketch_extrude_from_prompt" `
  -ContentType "application/json" `
  -Body '{"prompt":"draw a centered hexagon with side-friendly proportions","reference":"FRONT","offset":6.0,"orient_reference":"TOP","orient_offset":10.0,"height":20.0}'
```

This writes a generated profile JSON file and queues the Creo action.

The current pipeline version is exposed in `/health`, and successful profile generation now also returns:

- `shapeIntent`
- `effectiveShapeContract`

## Cut JSON Tool Example

```powershell
Invoke-RestMethod -Method Post `
  -Uri "http://127.0.0.1:39123/tools/create_plane_sketch_extrude_cut_json" `
  -ContentType "application/json" `
  -Body '{"reference":"TOP","offset":0.0,"orient_reference":"RIGHT","orient_offset":0.0,"height":6.0,"profile_json_file":"D:\\PTC\\CodexToolkitBridge\\queue\\cut_profile.json"}'
```

Optional face-specific overrides:

- `direction`
  Controls the blind-cut depth direction.
- `material_side`
  Controls which side of the closed sketch loop is treated as the cut region.

Default packaged rule:

- `direction` is inferred from the active face/reference and may be overridden explicitly.
- `material_side` defaults to the closed-sketch interior side and should only be overridden when a validated workflow truly needs the opposite region.

Example with explicit overrides:

```powershell
Invoke-RestMethod -Method Post `
  -Uri "http://127.0.0.1:39123/tools/create_plane_sketch_extrude_cut_json" `
  -ContentType "application/json" `
  -Body '{"reference":"FRONT","offset":80.0,"orient_reference":"TOP","orient_offset":0.0,"height":8.0,"direction":"side_one","material_side":"side_two","profile_json_file":"D:\\PTC\\CodexToolkitBridge\\queue\\cube_cut_back.json"}'
```
