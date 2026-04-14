# Creo TOOLKIT Equation Curve Sweep Interface

Date: 2026-04-14

Canonical action:
- `create_equation_curve_sweep`

Purpose:
- package the latest equation-curve-driven sweep route as a reusable queue interface
- support both material-add and material-remove semantics through one stable action

Queue contract:
- `action=create_equation_curve_sweep;operation={add|cut};profile={profile};radius={R}[;place_ref={plane}][;orient_ref={plane}][;pivot_ref={plane}][;flip={0|1}]`

Stable defaults:
- `operation=cut`
- `profile=triangle`
- `radius=0.1495`
- `place_ref=TOP`
- `orient_ref=RIGHT`
- `pivot_ref=FRONT`
- `flip=0`

Parameter rules:
1. trajectory source is the most recently created equation-curve feature
2. implementation must resolve that feature id to a curve geomitem selection before writing the trajectory collection
3. `operation=add` maps to:
   - `PRO_E_FEATURE_TYPE = PRO_FEAT_PROTRUSION`
   - `PRO_E_REMOVE_MATERIAL = PRO_SWEEP_MATERIAL_ADD`
4. `operation=cut` maps to:
   - `PRO_E_FEATURE_TYPE = PRO_FEAT_CUT`
   - `PRO_E_REMOVE_MATERIAL = PRO_SWEEP_MATERIAL_REMOVE`

Code ownership:
- queue parsing and dispatch:
  - `C:\Users\诸卓成\Documents\Playground\toolkit_app\src\modules\codex_queue_ui.inc`
- sweep orchestration:
  - `C:\Users\诸卓成\Documents\Playground\toolkit_app\src\modules\sweep\codex_sweep_equation_sweep.inc`
- sweep root/frame/profile builders:
  - `C:\Users\诸卓成\Documents\Playground\toolkit_app\src\modules\sweep\codex_sweep_newtree_builders.inc`

Official basis:
- `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit\includes\ProSweep.h`
- `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit\protkdoc\samples\UgCreoSweepCreate_c.html`

Compatibility rule:
- keep `create_helical_sweep_cut_json` as a compatibility route while later agents migrate plans to `create_equation_curve_sweep`
- new planners should prefer `create_equation_curve_sweep`

Current scope:
- packaging covers the queue contract and root material semantics
- profile-section initialization remains whatever the active latest sweep implementation provides
- do not reintroduce obsolete simple sweep tree routes into this interface
