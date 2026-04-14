# Creo TOOLKIT Queue Action Manual

Date: 2026-04-11

Scope:
- current queue actions parsed by `CodexQueuedActionsConsumeLine(...)`
- current packaged sequential actions executed by `CodexExecuteSequentialPackagedAction(...)`
- current recommended usage in `pending_actions.txt`
- current source-code orchestration and modification rules for later agents

Primary source files:
- [C:\Users\诸卓成\Documents\Playground\toolkit_app\src\modules\codex_queue_ui.inc](C:\Users\诸卓成\Documents\Playground\toolkit_app\src\modules\codex_queue_ui.inc)
- [C:\Users\诸卓成\Documents\Playground\toolkit_app\src\modules\codex_feature_ops.inc](C:\Users\诸卓成\Documents\Playground\toolkit_app\src\modules\codex_feature_ops.inc)
- [C:\Users\诸卓成\Documents\Playground\toolkit_app\src\modules\codex_sweep_ops.inc](C:\Users\诸卓成\Documents\Playground\toolkit_app\src\modules\codex_sweep_ops.inc)

## Canonical Rule For Later Agents

This is the canonical single manual for:

1. queue action names
2. queue parameter contracts
3. source file ownership
4. execution flow
5. safe modification points
6. mandatory documentation refresh steps

If later agents change queue behavior or packaged feature behavior, they must update this file first, not reconstruct the design from code every time.

## Source Architecture

### Top-level bridge

- [C:\Users\诸卓成\Documents\Playground\toolkit_app\src\codex_toolkit_bridge.c](C:\Users\诸卓成\Documents\Playground\toolkit_app\src\codex_toolkit_bridge.c)

Responsibilities:
- common includes
- shared constants
- low-level element helpers
- logging helpers
- shared utility wrappers
- includes the split `src\modules\*.inc` files

Rule:
- put generic low-level helpers here only
- do not add new queue contracts directly here if they belong in module files

### Queue and dispatch layer

- [C:\Users\诸卓成\Documents\Playground\toolkit_app\src\modules\codex_queue_ui.inc](C:\Users\诸卓成\Documents\Playground\toolkit_app\src\modules\codex_queue_ui.inc)

Responsibilities:
- parse queue lines into `CodexQueuedActions`
- define packaged action compatibility
- execute sequential packaged actions
- own command entry `CodexExecutePendingJobCommand(...)`

Key functions:
- `CodexQueuedActionsConsumeLine(...)`
- `CodexQueuedLinesAreSequentialCompatible(...)`
- `CodexExecuteSequentialPackagedAction(...)`
- `CodexExecutePendingJobCommand(...)`

Modification rule:
- any new queue action or queue parameter starts here
- do not add a feature executor without updating parser + sequential execution branch together

### General feature operations

- [C:\Users\诸卓成\Documents\Playground\toolkit_app\src\modules\codex_feature_ops.inc](C:\Users\诸卓成\Documents\Playground\toolkit_app\src\modules\codex_feature_ops.inc)

Responsibilities:
- datum plane creation
- part bootstrap
- equation curve creation
- general feature helpers
- round / chamfer / hole / analysis helpers

Key functions:
- `CodexCreatePartFromTemplate(...)`
- `CodexCreateDatumPlaneFromNamedReference(...)`
- `CodexCreateHelixEquationCurve(...)`
- `CodexCreatePrimaryRoundEdges(...)`
- `CodexCreateLowestYChamferEdge(...)`
- `CodexCreateHelicalSeedSketchesFromJsonFiles(...)`

Modification rule:
- if a capability is not sweep-specific, default to modifying this file
- equation curve belongs here, not in sweep module

### Section/profile construction

- [C:\Users\诸卓成\Documents\Playground\toolkit_app\src\modules\codex_profiles.inc](C:\Users\诸卓成\Documents\Playground\toolkit_app\src\modules\codex_profiles.inc)

Responsibilities:
- profile JSON loading
- section population helpers
- section finalize helpers
- sketch stability logic

Modification rule:
- reusable section logic goes here
- feature-tree ownership logic does not go here

### Open path sketch module

- [C:\Users\诸卓成\Documents\Playground\toolkit_app\src\modules\codex_open_path_sketch.inc](C:\Users\诸卓成\Documents\Playground\toolkit_app\src\modules\codex_open_path_sketch.inc)

Responsibilities:
- open path sketch section population
- open-path dimensioning/autodim/regenerate strategies

Modification rule:
- only open-path sketch-specific logic belongs here

### Sweep module

- [C:\Users\诸卓成\Documents\Playground\toolkit_app\src\modules\codex_sweep_ops.inc](C:\Users\诸卓成\Documents\Playground\toolkit_app\src\modules\codex_sweep_ops.inc)

Responsibilities:
- ordinary sweep feature-tree creation
- equation-curve-driven sweep path
- experimental helical tree investigations

Current reality:
- `create_helical_sweep_cut_json` currently dispatches to ordinary sweep based on equation curve
- true helical root-tree path is not stable and must not be treated as production-ready

Key functions:
- `CodexCreateHelicalSweepCutFromLoadedJson(...)`
- `CodexCreateCurveDrivenSweepCutFromLoadedJson(...)`

Modification rule:
- any sweep or helical experimentation stays isolated here
- do not move unstable sweep logic into `codex_feature_ops.inc`

## End-to-End Execution Flow

The queue system currently works like this:

1. user or agent writes queue lines into:
   - [D:\PTC\CodexToolkitBridge\queue\pending_actions.txt](D:\PTC\CodexToolkitBridge\queue\pending_actions.txt)
2. `CodexExecutePendingJobCommand(...)` loads all lines
3. each line is parsed by `CodexQueuedActionsConsumeLine(...)`
4. if actions are sequentially compatible, each line is executed by `CodexExecuteSequentialPackagedAction(...)`
5. that dispatcher calls the real feature executors in module files
6. logs are written to:
   - [D:\PTC\CodexToolkitBridge\queue\last_run_debug.txt](D:\PTC\CodexToolkitBridge\queue\last_run_debug.txt)

## Modification Workflow For New Or Changed Actions

If a later agent adds or changes a queue action, modify in this order:

1. parser
   - `CodexQueuedActions` fields
   - `CodexQueuedActionsConsumeLine(...)`
2. capability metadata
   - `CODEX_CAPABILITY_SPECS`
3. sequential compatibility
   - `CodexQueuedLinesAreSequentialCompatible(...)`
4. executor routing
   - `CodexExecuteSequentialPackagedAction(...)`
5. underlying feature implementation
   - correct module file
6. documentation
   - this manual
   - capability map
   - playbook index
7. build and publish

Do not change step 5 without steps 1 to 4 being synchronized.

## Design Rules By Capability Type

### Queue contract changes

Allowed place to define new action names:
- `codex_queue_ui.inc`

Do not:
- invent action names only in logs
- add hidden parameters that are not parsed from queue

### Equation curve

Canonical implementation owner:
- `codex_feature_ops.inc`

Rules:
- build the equation text first
- convert once to `wstring`
- write once to `PRO_E_CRV_ENTER_EQUATION`
- if direct tree create fails, XML fallback is the current stable path

### Ordinary sweep

Canonical implementation owner:
- `codex_sweep_ops.inc`

Rules:
- use public `ProSweep.h` tree shape
- `PRO_E_SWEEP_FRAME_COMP` owns trajectory selection
- `PRO_E_SWEEP_PROF_COMP -> PRO_E_SWEEP_SECTION -> PRO_E_SKETCHER` owns profile section
- current stable trajectory source is the equation curve feature

Current status:
- `create_incomplete` succeeds
- profile section population is still under active debugging

### Helical tree

Status:
- experimental only

Rule:
- do not package true helical root-tree as stable capability until `create_incomplete -> extract -> populate -> redefine` is validated in Creo

### Sketch and section work

Rule:
- treat standalone section behavior and feature-owned sketch section behavior as different systems
- if a feature owns a sketch section, populate that owned section
- do not assume standalone section success means feature redefine success

## Current Stable vs Experimental Paths

### Stable

- `create_part`
- `save_model`
- `analyze_current_solid`
- `analyze_helical_sweep_detail`
- `create_equation_curve`
- datum plane actions
- extrude / extrude-cut packaged actions
- revolve cut JSON
- round actions
- chamfer action

### Experimental or debug-only

- `create_helical_sweep_cut_json`
- `create_helical_seed_sketches_json`
- `test_helical_sweep_minimal_json`
- `create_independent_open_section_json`
- `test_custom_planes`
- `test_custom_plane_place`
- `test_custom_plane_orient`
- `test_custom_plane_aux`
- `set_reference_strategy`

## Current Ordinary Sweep Debug State

Current path:
- canonical: `create_equation_curve_sweep`
- compatibility alias: `create_helical_sweep_cut_json`
- both routes currently use equation curve as trajectory

Current known state:
- equation curve creation is working
- ordinary sweep `create_incomplete` is working
- current blocker is profile section populate/finalize during sweep

Canonical queue contract:
- `action=create_equation_curve_sweep;operation={add|cut};profile={profile};radius={R}[;place_ref={plane}][;orient_ref={plane}][;pivot_ref={plane}][;flip={0|1}]`

Stable defaults:
- `operation=cut`
- `profile=triangle`
- `radius=0.1495`
- `place_ref=TOP`
- `orient_ref=RIGHT`
- `pivot_ref=FRONT`
- `flip=0`

So later agents must not assume:
- the action name says “helical”
- therefore the implementation is true helical tree

That is false in the current codebase.

## Logging Rules

Every new executor should log:

1. `mode=...`
2. stage transitions
3. create/extract/redefine return values
4. section regenerate/shape results if section is involved
5. enough entity coordinates to locate failure

Do not log vague summaries only. Logs must identify the exact failing API stage.

## Safe Change Checklist

Before changing feature logic:

1. identify owner module
2. identify queue action name
3. identify parser fields
4. identify dispatcher branch
5. identify official sample or header basis
6. only then change implementation

After changing:

1. build
2. publish
3. run minimal queue
4. inspect `last_run_debug.txt`
5. update this manual if the queue contract or execution path changed

## Build and Publish

One-click build/publish script:

- [C:\Users\诸卓成\Documents\Playground\toolkit_app\build_and_publish.cmd](C:\Users\诸卓成\Documents\Playground\toolkit_app\build_and_publish.cmd)

Canonical behavior:
- build DLL
- publish `protk.dat`
- deploy DLL to bridge directory

## Mandatory Sync Rule

When any of the following changes:
- queue action name
- queue parameter set
- dispatch path
- canonical implementation file
- stable/experimental status

the agent must update:

1. this manual
2. [C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base\capability_map.md](C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base\capability_map.md)
3. [C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base\capability_map.json](C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base\capability_map.json)
4. [C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base\playbooks\README.md](C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base\playbooks\README.md)

Do not consider the packaging work complete before all four are synchronized.

## Queue Format

One action per line:

```txt
action={name};key1=value1;key2=value2;
```

Execution rules:
- one line means one queued action
- multiple lines execute in order
- `pending_actions.txt` is the active queue file
- current active queue path:
  - [D:\PTC\CodexToolkitBridge\queue\pending_actions.txt](D:\PTC\CodexToolkitBridge\queue\pending_actions.txt)

Recommended order:
1. `create_part`
2. feature creation actions
3. analysis or export actions if needed
4. `save_model`

## Stable Actions

### `create_part`

Purpose:
- bootstrap a new part

Queue:

```txt
action=create_part;name=demo_part;
```

Parameters:
- `name`

### `save_model`

Purpose:
- save current model

Queue:

```txt
action=save_model;suggestedName=demo_part;
```

Parameters:
- `suggestedName`

Alias:
- `save_current_model`

### `analyze_current_solid`

Purpose:
- dump current model topology and feature summary

Queue:

```txt
action=analyze_current_solid;
```

### `analyze_helical_sweep_detail`

Purpose:
- dump section-level detail for sweep/helical features

Queue:

```txt
action=analyze_helical_sweep_detail;
```

### `create_equation_curve`

Purpose:
- create datum curve from equation

Queue:

```txt
action=create_equation_curve;name=helix_spine;csys=PRT_CSYS_DEF;radius=0.700;length=5.100;pitch=0.300;param_min=0.0;param_max=1.0;
```

Parameters:
- `name`
- `csys`
- `radius`
- `length`
- `pitch`
- `param_min`
- `param_max`

Current rule:
- `R/L/p` are substituted to numeric text before write
- `t` is the only remaining variable
- equation is written as one complete multiline `wstring`

### `create_datum_plane`

Purpose:
- generic datum plane entry

Queue:

```txt
action=create_datum_plane;mode=plane;reference=FRONT;offset=5;
```

Parameters:
- `mode`
- `reference`
- `offset`

### `create_origin_datum_plane`

Purpose:
- create csys-offset plane from default origin directions

Queue:

```txt
action=create_origin_datum_plane;axis=RIGHT;offset=5;
```

Parameters:
- `axis`
- `offset`

### `create_plane_offset_datum_plane`

Purpose:
- create plane offset from an existing plane

Queue:

```txt
action=create_plane_offset_datum_plane;reference=TOP;offset=5;
```

Parameters:
- `reference`
- `offset`

### `create_two_offset_planes`

Purpose:
- create chained offset planes from a single reference

Queue:

```txt
action=create_two_offset_planes;reference=TOP;offset1=6;offset2=4;
```

Parameters:
- `reference`
- `offset1`
- `offset2`

### `create_plane_rectangle_sketch`

Purpose:
- create sketch only, no protrusion

Queue:

```txt
action=create_plane_rectangle_sketch;reference=RIGHT;offset=0;orient_reference=FRONT;orient_offset=0;length=10;width=6;profile=rectangle;
```

Parameters:
- `reference`
- `offset`
- `orient_reference`
- `orient_offset`
- `length`
- `width`
- `profile`

### `create_plane_sketch_extrude`

Purpose:
- sketch-first protrusion on created placement plane

Queue:

```txt
action=create_plane_sketch_extrude;reference=RIGHT;offset=0;orient_reference=FRONT;orient_offset=0;length=10;width=6;height=20;profile=rectangle;direction=1;material_side=interior;
```

Parameters:
- `reference`
- `offset`
- `orient_reference`
- `orient_offset`
- `length`
- `width`
- `height`
- `profile`
- `direction`
- `material_side`

### `create_plane_sketch_extrude_json`

Purpose:
- protrusion from `profile_json_file`

Queue:

```txt
action=create_plane_sketch_extrude_json;reference=RIGHT;offset=0;orient_reference=FRONT;orient_offset=0;height=20;profile_json_file=D:\path\profile.json;direction=1;material_side=interior;
```

Parameters:
- `reference`
- `offset`
- `orient_reference`
- `orient_offset`
- `height`
- `profile_json_file`
- `direction`
- `material_side`

### `create_plane_sketch_extrude_cut`

Purpose:
- sketch-first extrude cut

Queue:

```txt
action=create_plane_sketch_extrude_cut;reference=RIGHT;offset=0;orient_reference=FRONT;orient_offset=0;length=10;width=6;height=20;profile=rectangle;direction=1;material_side=interior;
```

### `create_plane_sketch_extrude_cut_json`

Purpose:
- extrude cut from `profile_json_file`

Queue:

```txt
action=create_plane_sketch_extrude_cut_json;reference=RIGHT;offset=0;orient_reference=FRONT;orient_offset=0;height=20;profile_json_file=D:\path\profile.json;direction=1;material_side=interior;
```

### `create_revolve_cut_json`

Purpose:
- revolve cut using section JSON

Queue:

```txt
action=create_revolve_cut_json;reference=TOP;orient_reference=RIGHT;section_json_file=D:\path\section.json;angle=360;
```

Parameters:
- `reference`
- `orient_reference`
- `section_json_file`
- `angle`

### `create_primary_round`

Queue:

```txt
action=create_primary_round;radius=1.0;
```

### `create_secondary_round`

Queue:

```txt
action=create_secondary_round;radius=0.5;
```

### `create_tertiary_round`

Queue:

```txt
action=create_tertiary_round;radius=0.25;
```

### `chamfer_edge`

Queue:

```txt
action=chamfer_edge;size=0.2;
```

### `create_centered_through_hole`

Queue:

```txt
action=create_centered_through_hole;diameter=5;count=1;spacing=10;placement=center;
```

### `create_centered_slot_cut`

Queue:

```txt
action=create_centered_slot_cut;slot_width=6;slot_length=20;placement=center;
```

## Supported But Debug-Oriented Actions

These exist in the parser and executor, but should be treated as debug/diagnostic unless explicitly validated for production use:

- `create_helical_sweep_cut_json`
- `create_helical_seed_sketches_json`
- `test_helical_sweep_minimal_json`
- `create_independent_open_section_json`
- `test_custom_planes`
- `test_custom_plane_place`
- `test_custom_plane_orient`
- `test_custom_plane_aux`
- `export_edges_sorted_by_y`
- `set_reference_strategy`

Current note:
- `create_helical_sweep_cut_json` currently dispatches to ordinary sweep + equation-curve trajectory logic, not a stable helical interface.
- later agents should prefer `create_equation_curve_sweep` and use `operation=add|cut` instead of creating separate add/cut actions.

## Additional Parsed Actions

These are recognized by the queue parser and remain available:

- `create_rect_block`
- `create_block`
- `create_hex_prism`
- `create_l_block`
- `create_block_on_new_planes`
- `create_circular_base`
- `create_cylinder`
- `create_bracket`
- `create_u_bracket`
- `create_phone_body`
- `create_phone`
- `create_through_hole`
- `cut_slot`
- `create_secondary_slot_cut`
- `cut_slot_secondary`
- `pattern_hole`
- `round_edge`
- `round_edge_secondary`

## Example Queue

```txt
action=create_part;name=equation_curve_sweep_debug;
action=create_equation_curve;name=helix_spine;csys=PRT_CSYS_DEF;radius=0.700;length=5.100;pitch=0.300;param_min=0.0;param_max=1.0;
action=create_equation_curve_sweep;operation=cut;profile=triangle;radius=0.1495;place_ref=TOP;orient_ref=RIGHT;pivot_ref=FRONT;flip=0;
action=save_model;suggestedName=equation_curve_sweep_debug;
```

## Refresh Rule

Whenever a queue action is added, removed, renamed, or repackaged, update all of:

1. this manual
2. [C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base\capability_map.md](C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base\capability_map.md)
3. [C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base\capability_map.json](C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base\capability_map.json)
4. [C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base\playbooks\README.md](C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base\playbooks\README.md)

Do not publish a packaged interface refresh without updating the documentation set in the same change.
