# Creo Official API Next Validation Steps

Updated: 2026-04-02

This file captures the next smallest validation loop after the new `cli-anything-creo` harness was built and verified.

## Current confirmed state

- Local Creo installation exists.
- Local Pro/TOOLKIT headers and libraries exist.
- Local knowledge base search works.
- `cli-anything-creo` works.
- Toolkit DLL build works.
- Latest deployed DLL:
  - `D:\PTC\CodexToolkitBridge\x86e_win64\codex_toolkit_bridge_20260402_133103.dll`
- Registration file:
  - `D:\PTC\CodexToolkitBridge\protk.dat`

## Recommended exact command sequence

From:

- `C:\Users\诸卓成\Documents\Playground\toolkit_app\agent-harness`

Run:

```powershell
python -m cli_anything.creo workspace status
python -m cli_anything.creo env doctor
python -m cli_anything.creo kb search ProFeatureWithoptionsCreate
python -m cli_anything.creo sample find TestExtrude
python -m cli_anything.creo sample find UgSktFirstFeatureCreate
python -m cli_anything.creo env build
python -m cli_anything.creo registry show
python -m cli_anything.creo guide next
```

## Manual validation inside Creo

1. Open Creo Parametric.
2. Go to:
   - `Tools -> Auxiliary Applications -> Register`
3. Register:
   - `D:\PTC\CodexToolkitBridge\protk.dat`
4. Confirm the Toolkit app loads successfully.
5. Verify the bridge entry points are reachable:
   - `user_initialize`
   - `user_terminate`
6. Validate one minimal official path only:
   - current model retrieval
   - one first-feature or simple protrusion route

## Official samples to use first

- `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit\protk_appls\pt_userguide\ptu_featcreat\UgSktFirstFeatureCreate.c`
- `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit\protk_appls\pt_examples\pt_feature\TestExtrude.c`
- `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit\protk_appls\pt_examples\pt_feature\SketchFeatureCreate.c`

## Bridge code anchors

- `C:\Users\诸卓成\Documents\Playground\toolkit_app\src\codex_toolkit_bridge.c`
- `ProMdlCurrentGet` calls already exist in the bridge.
- `ProFeatureWithoptionsCreate` calls already exist in the bridge.
- Entry points already exist:
  - `user_initialize`
  - `user_terminate`

## What to verify next

The next pass should answer these yes/no questions:

1. Does Creo load `CodexToolkitBridge` with no registration error?
2. Does the loaded Toolkit app stay resident without immediate unload/crash?
3. Can the current model be retrieved from the bridge while Creo is open?
4. Can one official `ProFeatureWithoptionsCreate(...)` path complete for a minimal feature?

## One observed build caveat

During validation, one `env build` attempt failed because:

- `codex_toolkit_bridge.obj` was temporarily locked

The immediate retry succeeded and published a new DLL. If this repeats:

- close anything holding the object file
- retry the build once before deeper debugging
