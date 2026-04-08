---
name: "cli-anything-creo"
description: "Use when the user wants to learn local official Creo Pro/TOOLKIT APIs, inspect Toolkit readiness, search mirrored official samples, build the Toolkit DLL, and prepare real Creo-side validation."
---

# cli-anything-creo

Use this CLI when the task is about the local Creo official API workflow rather than generic CAD advice.

## What it wraps

- local Creo install at `D:\PTC\Creo10M050\Creo 10.0.5.0`
- local Toolkit workspace at `C:\Users\诸卓成\Documents\Playground\toolkit_app`
- offline official knowledge base mirrored under `knowledge_base`
- existing doctor, preflight, and build scripts

## High-value commands

```powershell
cli-anything-creo workspace status
cli-anything-creo env doctor
cli-anything-creo env preflight
cli-anything-creo env build
cli-anything-creo kb search ProFeatureWithoptionsCreate
cli-anything-creo sample find TestExtrude
cli-anything-creo plane queue --reference FRONT --offset 5
cli-anything-creo plane queue --kind place
cli-anything-creo plane show-queue
cli-anything-creo registry show
cli-anything-creo guide next
```

Use `--json` for structured agent-readable output.
