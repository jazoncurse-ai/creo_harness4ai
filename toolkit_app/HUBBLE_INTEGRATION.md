# Hubble Knowledge Pack Integration

This document defines the minimal bridge from the local Creo TOOLKIT knowledge base into the hot-reload planning chain.

## Goal

Let the natural-language planner load:

- official PTC sample knowledge
- validated playbooks
- recent local cases
- an ability/call-chain mapping

Then pass that context into the plan that Bernoulli/Bohr consume.

## Current State

The workspace already has:

- a hot-reload Node planner: `creo_copilot_server.js`
- a fresh-load worker: `creo_hot_reload_worker.js`
- a local knowledge base:
  - `toolkit_app/knowledge_base/docs_raw`
  - `toolkit_app/knowledge_base/docs_parsed`
  - `toolkit_app/knowledge_base/index`
  - `toolkit_app/knowledge_base/playbooks`
  - `toolkit_app/knowledge_base/cases`

The knowledge base already supports:

- `kb.js search <query>`
- `kb.js auto <query>`
- `kb.js case ...`

So the lowest-risk integration is to reuse that structure instead of inventing a second knowledge store.

## Current Mainline Baseline

Use this as the default planning baseline unless a newer validated case replaces it:

- active mainline: `ribs=3 staged sketch -> external sketch protrusion`
- disabled known crash path: `ribs=2`
- queued action fields to preserve in the planner protocol:
  - `hole`
  - `slot`
  - `pattern`
  - `round`
  - `chamfer`
  - `reference_strategy`

## Minimal Contract

The planner should produce a `knowledgePack` object alongside the current intent and execution plan.

Recommended shape:

```json
{
  "query": "create a bracket with holes",
  "intent": { "...": "..." },
  "officialSources": [
    {
      "title": "SketchFeatureCreate.c",
      "sourcePath": "D:\\PTC\\...",
      "snippet": "..."
    }
  ],
  "playbooks": [
    {
      "title": "first_feature_success",
      "sourcePath": "C:\\Users\\...\\playbooks\\...",
      "snippet": "..."
    }
  ],
  "cases": [
    {
      "title": "2026-03-19_creo_toolkit_first_feature_success",
      "sourcePath": "C:\\Users\\...\\cases\\...",
      "snippet": "..."
    }
  ],
  "abilityMap": [
    {
      "intent": "create_block",
      "capability": "first_feature_extrude",
      "recommendedCallChain": [
        "ProFeatureWithoptionsCreate",
        "ProFeatureElemtreeExtract",
        "ProSection2DAlloc",
        "ProFeatureWithoptionsRedefine"
      ]
    }
  ],
  "constraints": [
    "Do not restart Creo for planner changes.",
    "Do not mutate the stable DLL for logic that can live in Node.",
    "Prefer official samples over inferred behavior."
  ]
}
```

The current server now exposes this contract through stable endpoints:

- `GET /api/pipeline/status` for the capability catalog and hot-reload status
- `GET /api/pipeline/capabilities` for the raw capability map
- `GET /api/nl/context?prompt=...` for a prompt-scoped knowledge pack
- `POST /api/nl/parse` for intent + knowledge pack
- `POST /api/nl/plan` for plan + knowledge pack
- `POST /api/nl/execute` for job + knowledge pack
- `GET /ui/nl` for the lightweight browser console

## Recommended Flow

### 1. Hubble reads knowledge first

Hubble should query the local knowledge base before building a plan:

- search official sources by API name, sample name, or error code
- search validated playbooks
- search recent cases
- infer the recommended call chain from official samples

### 2. Hubble converts knowledge into capabilities

Keep the knowledge base as raw evidence, but map it to a small capability vocabulary:

- `first_feature_extrude`
- `sketch_driven_feature`
- `through_hole`
- `save_model`
- `menu_prompt`

That mapping is the bridge between “what the docs say” and “what Bernoulli/Bohr can execute.”

### 3. Bernoulli/Bohr consumes a bounded package

Bohr should not read the raw docs directly during execution.
In this workspace, Bohr means Darwin (`agent_id=019d1121-47d4-7560-adb7-14c29953ce95`).
It should receive:

- intent
- capability
- recommended call chain
- official source references
- playbook references
- case references
- constraints

This keeps execution deterministic and prevents the planner from drifting away from the official sample structure.

## Minimal Implementation Plan

### Phase A: zero-risk, doc-only alignment

No code changes required beyond the existing knowledge base.

Recommended action:

- add a `knowledgePack` section to the planner output
- keep it sourced from the current `kb.js auto` logic
- document the contract for later use by Hubble/Bernoulli/Bohr

### Phase B: wire planner output

Extend `creo_nl_orchestrator.js` so `createExecutionJob(prompt)` returns:

- `intent`
- `plan`
- `knowledgePack`

The job queue should also write:

- `D:\PTC\CodexToolkitBridge\queue\pending_context.json`

This is the smallest code change that makes the new structure visible to the hot-reload chain.

### Phase C: optional server endpoint

Add a read-only endpoint in `creo_copilot_server.js`:

- `GET /api/nl/context?prompt=...`

It should return the same `knowledgePack` without creating a job.

This makes Hubble inspection and debugging easier without affecting Creo execution.

The browser UI at `GET /ui/nl` can be used as the front-end entry while you keep Creo open.

## Why This Is Better Than Ad-Hoc Prompting

- It keeps official knowledge and validated local experience separated.
- It gives Bernoulli/Bohr a stable, small input contract.
- It avoids rereading the whole knowledge base on every execution step.
- It fits the existing hot-reload design: change Node-side planning logic, not the Creo DLL.

## Recommended Next Step

Implement `knowledgePack` in the orchestrator first.

That gives Hubble a stable output surface before any execution-layer changes.
