# Playground Quick Start

This workspace uses Node.js scripts for Creo tools, bridges, and hot-reload planners.

## Run any JavaScript file

Use Node directly:

```powershell
node .\creo_hot_reload_worker.js
```

Or use the helper script:

```powershell
.\run_js.ps1 creo_hot_reload_worker.js
.\run_js.ps1 creo_hot_reload_worker.js --prompt "create block 100x60x20"
```

You can also pass an absolute path:

```powershell
.\run_js.ps1 creo_copilot_server.js
```

## Common project scripts

From this folder:

```powershell
npm run creo:copilot
npm run creo:hotreload
npm run creo:bridge
npm run creo:doctor
```

## What each main script does

- `creo_copilot_server.js` - HTTP server for prompt parsing and execution planning.
- `creo_hot_reload_worker.js` - Reloads the latest planner code from disk on each run.
- `creo_nl_orchestrator.js` - Parses prompts, builds plans, and writes Toolkit queue files.
- `creo_bridge_server.js` - Bridge/diagnostics server for Creo integration paths.

## Hot reload workflow

1. Edit `creo_nl_orchestrator.js` or any planner module.
2. Save the file.
3. Call the Copilot API again, or run `.\run_js.ps1 creo_hot_reload_worker.js --prompt "..."`
4. The next run uses the latest code without restarting Creo.

## Creo menu UI

When the Toolkit DLL is loaded in Creo, use the `Codex` menu buttons:

- `Prompt & Queue` to enter a natural-language instruction from inside Creo.
- `Start Copilot Server` to launch the local planner server.
