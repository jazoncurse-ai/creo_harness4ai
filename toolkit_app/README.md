# Codex Toolkit Bridge

Minimal official Creo Pro/TOOLKIT DLL scaffold for this workspace.

## What is ready

- Source entry points: `src/codex_toolkit_bridge.c`
- Build script: `build_toolkit.ps1`
- Registration file: `protk.dat`
- Message files: `text/usascii/codex_msgs.txt`, `text/chinese_cn/codex_msgs.txt`
- Diagnostics: `..\creo_toolkit_doctor.js`

## Build

```powershell
powershell -ExecutionPolicy Bypass -File .\toolkit_app\build_toolkit.ps1
```

This now:

1. Builds `toolkit_app/x86e_win64/codex_toolkit_bridge.dll`
2. Publishes an ASCII-only deployment to `D:\PTC\CodexToolkitBridge`
3. Writes deployed registration file to `D:\PTC\CodexToolkitBridge\protk.dat`

## Load In Creo

Use either:

- `Tools -> Auxiliary Applications -> Register` and select `D:\PTC\CodexToolkitBridge\protk.dat`
- Add the line from `config.pro.snippet.txt` into `config.pro`

## Notes

- The deploy path is intentionally ASCII-only because older Toolkit registration paths can be fragile with non-ASCII usernames.
- Current diagnostics may still report shell-level license warnings; the Toolkit DLL build itself is complete.

## Hot Reload Loop

The Creo-loaded DLL stays stable. The mutable planning logic now lives in the Node-side Copilot/orchestrator layer and is reloaded on every request.

- Edit `creo_nl_orchestrator.js` for prompt parsing and plan generation changes.
- Keep `creo_copilot_server.js` running.
- Call the Copilot API again after saving the change.
- Creo does not need to restart for those planner changes to take effect.

## Creo Menu UI

The Toolkit menu now includes UI buttons for the hot-reload flow:

- `Prompt & Queue` opens a prompt box and immediately writes the latest Toolkit queue.
- `Start Copilot Server` launches the local Node HTTP server if it is not already running.

This is the preferred way to drive the hot-reload loop from inside Creo.

Web entry for the same hot-reload flow:

- `GET http://localhost:3001/ui/nl`
- `GET http://localhost:3001/api/pipeline/status`
- `GET http://localhost:3001/api/nl/context?prompt=...`
- `POST http://localhost:3001/api/plm/component-modifiers`

Validation endpoint:

- `POST http://localhost:3001/api/nl/reload`

The response includes the current orchestrator file timestamp so you can confirm the host has picked up the latest code.

## Windchill/PLM Modifier Export

The Toolkit Copilot server now supports exporting:

- current displayed components (from diagnostics candidates)
- corresponding Windchill/PLM modifier

UI usage:

1. Open `http://localhost:3001/ui/nl`
2. Click `提取组件修改者表`
3. Check output files:
   - `creo_output/component_part_modifier_table.csv`
   - `creo_output/component_part_modifier_table.md`

API usage:

```powershell
Invoke-RestMethod -Uri "http://127.0.0.1:3001/api/plm/component-modifiers" -Method Post -ContentType "application/json" -Body "{}"
```

Optional custom component list:

```json
{
  "components": [
    { "partName": "ABC-123", "sourcePath": "wt.part://ABC-123" },
    "DEF-456"
  ]
}
```

Environment variables for Windchill:

- `WINDCHILL_BASE_URL` (required to query PLM)
- `WINDCHILL_PARTS_PATH` (default `/Windchill/servlet/odata/v5/ProdMgmt/Parts`)
- `WINDCHILL_PART_NAME_FIELD` (default `Name`)
- `WINDCHILL_MODIFIER_FIELD` (default `LastModifiedBy`)
- Auth:
  - `WINDCHILL_TOKEN` (Bearer) or
  - `WINDCHILL_USERNAME` + `WINDCHILL_PASSWORD` (Basic)

Direct CLI check:

```powershell
node .\creo_hot_reload_worker.js --prompt "create block 100x60x20"
node .\creo_hot_reload_worker.js --context --prompt "create block 100x60x20"
```

That command loads the latest planner code from disk each time it runs.

## Local Knowledge Base

This workspace now also includes a local, offline Creo TOOLKIT knowledge system:

- Root: `toolkit_app/knowledge_base`
- Capability map: `toolkit_app/knowledge_base/capability_map.md`
- Update command: `powershell -ExecutionPolicy Bypass -File .\toolkit_app\update_knowledge.ps1`
- Search command: `powershell -ExecutionPolicy Bypass -File .\toolkit_app\update_knowledge.ps1 -Query "ProFeatureWithoptionsCreate"`
- Auto advisor: `powershell -ExecutionPolicy Bypass -File .\toolkit_app\update_knowledge.ps1 -Auto -Query "如何创建草绘拉伸"`

The knowledge base mirrors official PTC sample files, parses them into searchable chunks, and keeps validated workflows in `playbooks/` with real debug sessions in `cases/`.
The current modeling mainline is:

- `ribs=3 staged sketch -> external sketch protrusion`

And the known crash path is:

- `ribs=2`

The current capability protocol also includes:

- `hole`
- `slot`
- `pattern`
- `round`
- `chamfer`
- `reference_strategy`

If you want the knowledge package to feed the hot-reload planner, see:

- `toolkit_app/HUBBLE_INTEGRATION.md`

## Agent Pipeline (Carson -> Plato -> Bohr)

The coding workflow for Creo modeling tasks is now fixed as a 3-step pipeline:

1. `Carson`: extract logs/evidence and split the problem
2. `Plato`: map to official docs/samples and produce bounded recommendations
3. `Bohr`: implement minimal safe code changes and verify

See: `toolkit_app/AGENT_PIPELINE.md`

## Bohr Official Modeling Baseline

Bohr now has a fixed official-sample modeling baseline:

- `toolkit_app/BOHR_OFFICIAL_MODELING_GUIDE.md`

This guide tells Bohr which official Creo TOOLKIT samples to use for:

- first feature extrusion
- sketch feature and sketched curve logic
- external sketch driven solid features
- section build rules
- complex multi-feature reference patterns

## Bohr Execution Team

The execution layer is now also deployed as a Bohr-led modular team architecture:

- `toolkit_app/BOHR_EXECUTION_TEAM.md`

This structure is optimized for efficiency:

- Bohr is the execution lead and integrator
- In this workspace, Bohr means Darwin (`agent_id=019d1121-47d4-7560-adb7-14c29953ce95`)
- Hubble owns hot-reload host and front-end plumbing
- Bernoulli owns natural-language to action-protocol planning
- execution logic is split into modules instead of one monolithic feature path

The module split is:

- selection/reference
- section/sketch
- base feature
- secondary feature
- pattern/refinement
- logging/validation

## References

- Core of a Creo Toolkit Application
  https://support.ptc.com/help/creo_toolkit/protoolkit_plus/usascii/creo_toolkit/user_guide/Core_of_a_Creo_Toolkit_Application.html
- Registry Files
  https://support.ptc.com/help/creo_toolkit/protoolkit_pma/r12/usascii/creo_toolkit/user_guide/Registry_Files.html
- Linking Creo TOOLKIT Applications
  https://support.ptc.com/help/creo_toolkit/protoolkit_plus/usascii/creo_toolkit/user_guide/Linking_Creo_Toolkit_Applications.html
