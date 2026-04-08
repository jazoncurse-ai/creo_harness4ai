# Creo Copilot

This is the orchestration layer for natural-language-driven Creo work.

## What it does now

- Parses a Chinese prompt into structured intent JSON
- Builds a small execution plan for supported geometry
- Writes job artifacts into `creo_output/jobs/<job_id>`
- Writes stable Toolkit queue files into `D:\PTC\CodexToolkitBridge\queue`
- Exposes HTTP endpoints for parse, plan, and execute

## Current supported prompt family

- Block only: `创建一个100x60x20的长方体`
- Block with centered through hole:
  `创建一个100x60x20的长方体，中间打一个直径10的通孔`

## Start the server

```powershell
npm run creo:copilot
```

## Run from Creo UI

If the Codex Toolkit is loaded in Creo, use the `Codex` menu:

- `Prompt & Queue` opens a prompt dialog and writes fresh queue files.
- `Start Copilot Server` starts the local planner server when needed.

That gives you a UI-driven loop without restarting Creo for planner changes.

## HTTP endpoints

- `GET /api/health`
- `POST /api/nl/parse`
- `POST /api/nl/plan`
- `POST /api/nl/execute`

Example body:

```json
{
  "prompt": "创建一个100x60x20的长方体，中间打一个直径10的通孔，名字叫demo_block"
}
```

## Output

Each execute call creates:

- `intent.json`
- `execution_plan.json`
- `job.json`

under:

- `creo_output/jobs/<job_id>`

and updates the Toolkit queue:

- `D:\PTC\CodexToolkitBridge\queue\pending_job.txt`
- `D:\PTC\CodexToolkitBridge\queue\pending_actions.txt`
- `D:\PTC\CodexToolkitBridge\queue\pending_summary.txt`

## Why this is better

- The Toolkit DLL can stay stable
- Most natural-language changes happen outside Creo
- Recompiling the DLL should become much less frequent
- Creo only needs to read a small, predictable command format

## Recommended architecture

1. `creo_copilot_server.js`
   Natural language entry and orchestration
2. `creo_nl_orchestrator.js`
   Intent parsing, planning, queue writing
3. `toolkit_app`
   Native Creo execution layer

## Next step

Map `pending_actions.txt` to real Toolkit actions such as:

- `create_part`
- `create_block`
- `create_through_hole`
- `save_model`
