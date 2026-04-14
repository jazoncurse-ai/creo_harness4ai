# Capability Map

This file maps:

1. natural language modeling intent
2. middle action protocol
3. Bohr capability modules and official sample basis

Bohr means Darwin in this workspace (`agent_id=019d1121-47d4-7560-adb7-14c29953ce95`).

## Contract

- Hubble reads the user request and emits a bounded action plan.
- Bohr executes only the capability modules listed here.
- If a capability is marked `planned` or `experimental`, Hubble should label it before execution.
- The current bracket mainline is `ribs=3 staged sketch -> external sketch protrusion`.
- The `ribs=2` bracket route is a disabled known crash path and must not be recommended.

## Queue Fields

The queue layer now treats these fields as first-class capability inputs:

- `datum_plane`
- `datum_plane_mode`
- `hole`
- `slot`
- `pattern`
- `round`
- `chamfer`
- `reference_strategy`

Recommended queue order:

1. `create_part`
2. base feature
3. secondary features or holes
4. `save_model`

## Queue Action Manual

Canonical manual:

- [C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base\docs_raw\playbooks\2026-04-11_creo_toolkit_queue_action_manual.md](C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base\docs_raw\playbooks\2026-04-11_creo_toolkit_queue_action_manual.md)

Maintenance rule:

- any queue action add/remove/rename/repackage must update the queue action manual in the same change
- do not treat bridge refresh as complete until manual, capability map, and playbook index are synchronized

## Capability Matrix

| Intent family | Common user phrasing | Middle actions | Bohr modules | Official basis | Status |
| --- | --- | --- | --- | --- | --- |
| `part_bootstrap` | 新建零件, create part, 空白 PART | `action=create_part;name={part_name}` | `CodexCreatePartFromTemplate`, `ProMdlCurrentGet`, `ProMdlTypeGet`, `ProMdlNameGet` | Creo Toolkit core / registry docs | `bootstrap_only` |
| `solid_block` | 长方体, 方块, block, box | `action=create_part` -> `action=create_block` -> `action=save_model` | `CodexCreateRectangleSketchCurve`, `CodexBuildRectangleSection`, `CodexCreateSketchExtrudeFeature` | `UgSktFirstFeatureCreate.c`, `SketchFeatureCreate.c`, `TestExtrude.c` | `ready` |
| `solid_cylinder` | 圆柱, cylinder | `action=create_part` -> `action=create_cylinder` -> `action=save_model` | `CodexBuildCircleSection`, `CodexCreateCylinderFeature`, `CodexCreateSketchExtrudeFeature` | `SketchFeatureCreate.c`, `TestExtrude.c` | `ready` |
| `bracket_family` (base) | 支架, U型支架, bracket | `action=create_part` -> `action=create_bracket` -> `action=save_model` | `CodexCreateBracketFeature`, `CodexBuildBracketSection`, `CodexCreateSketchExtrudeFeature` | `UgSktFirstFeatureCreate.c`, `SketchFeatureCreate.c`, `TestExtrude.c` | `ready` |
| `bracket_family` (ribs=1/2/3) | 加筋支架, strengthening ribs | `action=create_bracket;...;ribs=1/2/3` | `CodexCreateBracketRibFeature`, `CodexCreateBracketSecondFeaturePlaceholder`, `CodexCreateBracketSecondFeatureStagedSketch`, `CodexCreateExternalSketchProtrusion` | `SketchFeatureCreate.c`, `TestExtrude.c`, `UgSktExtrusionProtrusionExtSkt.c` | `ribs=1 experimental`, `ribs=2 disabled_known_crash_path`, `ribs=3 active_mainline` |
| `through_hole` | 通孔, 孔, 打孔, through hole | `action=create_part` -> `action=create_through_hole` -> `action=save_model` | `pending_hole_feature_executor` | `SketchFeatureCreate.c`, `TestExtrude.c` | `planned` |
| `save_model` | 保存, 另存, 输出模型 | `action=save_model;suggestedName={part_name}` | `ProMdlSave` | Creo Toolkit save flow | `ready` |
| `equation_curve` | 方程曲线, curve from equation, 螺旋线轨迹 | `action=create_part` -> `action=create_equation_curve` -> `action=save_model` | `CodexCreateHelixEquationCurve`, `CodexCreateEquationCurveFeature`, `ProElemtreeFromXMLCreate` | `ProDtmCrv.h`, `ProElement.h` | `ready` |
| `equation_curve_sweep` | 扫描生成, 扫描切除, equation curve sweep, 螺旋扫描替代方案 | `action=create_part` -> `action=create_equation_curve` -> `action=create_equation_curve_sweep;operation={add|cut}` -> `action=save_model` | `CodexCreateEquationCurveSweep`, `CodexBuildSweepRootFromGuide`, `CodexBuildSweepFrameCompFromGuide`, `CodexBuildSweepProfileCompFromGuide` | `ProSweep.h`, `UgCreoSweepCreate.c` | `ready` |

## Reserved Extensions

These are useful for future planner expansion, but Bohr is not wired for them yet.

- `cut_slot`
- `pattern_hole`

## Datum Plane Interface Contract

Future agents should treat datum-plane creation as two distinct ready interfaces:

- `create_plane_offset_datum_plane`
  Use when the user references an existing plane or planar face.
  Queue form:
  `action=create_plane_offset_datum_plane;reference={plane_name};offset={d}`
  Semantics:
  offset direction is the reference plane normal, so no extra direction parameter is needed.
  Official basis:
  `UgDatumCreate.c`, `TestDtmPln.c`, `ProDtmPln.h`

- `create_origin_datum_plane`
  Use when the user explicitly wants origin/default-csys directional construction.
  Queue form:
  `action=create_origin_datum_plane;axis=FRONT/TOP/RIGHT;offset={d}`
  Semantics:
  `FRONT/TOP/RIGHT` are mapped to the default csys X/Y/Z directions.
  Official basis:
  `TestDtmPln.c`, `UtilTree.c`, `ProDtmPln.h`

- `create_datum_plane`
  Generic compatibility action.
  Default interpretation in the current project:
  `mode=plane`
  Recommended explicit form:
  `action=create_datum_plane;mode=plane;reference={plane_name};offset={d}`

## Extrude Interface Contract

Future agents should treat sketch-first protrusion on newly created datum planes as a packaged ready interface:

- `create_plane_sketch_extrude`
  Use when the user wants:
  create one new placement plane first, then sketch on that new plane, then extrude using an existing orientation reference plane.
  Queue form:
  `action=create_plane_sketch_extrude;profile=rectangle;reference={place_plane};offset={d1};orient_reference={orient_plane};orient_offset={d2};length={L};width={W};height={H}`
  Semantics:
  1. create the placement datum plane from `reference`
  2. use `orient_reference` directly as the sketch orientation reference
  3. create the sketch on the new placement plane
  4. extrude the sketch into a protrusion
  Current stable profile:
  `profile=rectangle`
  Official basis:
  `UgDatumCreate.c`, `TestDtmPln.c`, `UgSktFirstFeatureCreate.c`, `SketchFeatureCreate.c`, `TestExtrude.c`

- `create_plane_sketch_extrude_cut`
  Use when the user wants:
  create one new placement plane first, then sketch on that new plane, then remove material with an extrude cut using an existing orientation reference plane.
  Queue form:
  `action=create_plane_sketch_extrude_cut;profile=rectangle;reference={place_plane};offset={d1};orient_reference={orient_plane};orient_offset={d2};length={L};width={W};height={H};direction={side_one|side_two};material_side={side_one|side_two}`
  Semantics:
  1. create the placement datum plane from `reference`
  2. use `orient_reference` directly as the sketch orientation reference
  3. create the sketch on the new placement plane
  4. extrude the sketch as a material-removing cut
  5. `direction` controls blind depth direction
  6. `material_side` controls which side of the closed loop is removed
  Current stable profile:
  `profile=rectangle`
  Default cut-region rule:
  keep `material_side` on the closed-sketch interior unless an explicit override is required
  Official basis:
  `UgDatumCreate.c`, `TestDtmPln.c`, `SketchFeatureCreate.c`, `TestExtrude.c`, `UgSktExtrusionCut.c`

- `create_plane_sketch_extrude_json`
  Use when the user wants:
  create one new placement plane first, then extrude a custom LLM-generated 2D B-rep profile using an existing orientation reference plane.
  Queue form:
  `action=create_plane_sketch_extrude_json;reference={place_plane};offset={d1};orient_reference={orient_plane};orient_offset={d2};height={H};profile_json_file={abs_path}`
  Semantics:
  1. load `profile_json_file`
  2. validate `brep-2d.v1`
  3. create the placement datum plane
  4. use `orient_reference` directly as the sketch orientation reference
  5. convert topology into section entities
  6. run the fixed sketch pipeline
  7. extrude the resulting sketch
  Current stable profile-json baseline:
  outer loop only, line edges only
  Official basis:
  `UgDatumCreate.c`, `TestDtmPln.c`, `SketchFeatureCreate.c`, `TestExtrude.c`

- `create_plane_sketch_extrude_cut_json`
  Use when the user wants:
  create one new placement plane first, then remove material using a custom LLM-generated 2D B-rep profile and an existing orientation reference plane.
  Queue form:
  `action=create_plane_sketch_extrude_cut_json;reference={place_plane};offset={d1};orient_reference={orient_plane};orient_offset={d2};height={H};profile_json_file={abs_path};direction={side_one|side_two};material_side={side_one|side_two}`
  Semantics:
  1. load `profile_json_file`
  2. validate `brep-2d.v1`
  3. create the placement datum plane
  4. use `orient_reference` directly as the sketch orientation reference
  5. convert topology into section entities
  6. run the fixed sketch pipeline
  7. extrude-cut the resulting sketch with blind depth
  8. `direction` controls blind depth direction
  9. `material_side` controls which side of the closed loop is removed
  Current stable profile-json baseline:
  outer loop only, line edges only
  Default cut-region rule:
  keep `material_side` on the closed-sketch interior unless an explicit override is required
  Official basis:
  `UgDatumCreate.c`, `TestDtmPln.c`, `SketchFeatureCreate.c`, `TestExtrude.c`, `UgSktExtrusionCut.c`

- `create_revolve_cut_json`
  Use when the user wants:
  create an internal-sketch revolve cut from a named sketch plane, a named orientation plane, and an explicit revolve-section JSON file.
  Queue form:
  `action=create_revolve_cut_json;reference={place_plane};orient_reference={orient_plane};section_json_file={abs_path};angle={deg}`
  Semantics:
  1. load `section_json_file`
  2. validate `revolve-section.v1`
  3. create an incomplete revolve-cut feature using the named sketch plane and orientation plane
  4. use an internal sketch centerline as the revolve axis
  5. populate the sketch with explicit `line` / `centerline` / `arc` entities
  6. run section finalize and redefine the feature
  Current stable section-json baseline:
  `centerline`, `line`, `arc`
  Official basis:
  `UgSktRevolveThinCut.c`, `ProRevolve.h`

- `create_block_on_new_planes`
  Compatibility alias for the same rectangle route.
  Future agents should prefer `create_plane_sketch_extrude`.

## Sketch Interface Contract

Profile builders now share a 2D B-rep topology core:

- `vertices`
- `edges`
- `loops`
- `profile`

Current stable edge kind:

- `line`

Agent/LLM rule:

1. decide or generate bounded 2D profile topology
2. let the bridge convert topology to Creo section entities
3. always reuse the fixed sketch pipeline for projection, autodim, regenerate, write-back, and redefine

Preferred contract:

- `profile_json.version = "brep-2d.v1"`
- `profile_json.units = "mm"`
- `profile_json.vertices = [{ "id": "v1", "x": ..., "y": ... }]`
- `profile_json.edges = [{ "id": "e1", "kind": "line", "start": "v1", "end": "v2" }]`
- `profile_json.loops = [{ "id": "outer", "edge_ids": ["e1","e2","e3","e4"] }]`
- `profile_json.profile.outer_loop = "outer"`

Current bridge baseline:

- outer closed loop only
- line edges only
- one profile per sketch

The LLM should generate topology, not raw Creo API call sequences.

## Open Path Sketch Interface Contract

Future agents should treat current-model open-path sketch creation as a fixed ready interface:

- `create_helical_seed_sketches_json`
  Queue form:
  `action=create_helical_seed_sketches_json;path_json_file={abs_path}[;profile_json_file={abs_path}]`
  Stable scope:
  current-model sketch feature creation from split ordinary sketch JSON, with the path sketch allowed to remain open.
  Mandatory pipeline:
  1. create incomplete sketch feature on named sketch/orientation planes
  2. get the feature-owned `PRO_E_SKETCHER` section
  3. project stable references into the active section
  4. add open-path geometry entities to that section
  5. add an explicit `PRO_TK_DIM_LINE` driving dimension for the first line
  6. add location dimensions from projected references
  7. run `ProSectionAutodim`
  8. run `ProSectionRegenerate`
  9. validate `ProSectionShapeGet`
  10. write back and redefine the sketch feature
  Failure-avoidance rules:
  - do not use the old `manual dims + solve only` route as the mainline
  - do not skip the explicit first-line length dimension
  - keep Intent Manager off when using `Solve/Autodim/Regenerate`
  - log section coordinates and line length before degeneracy checks
  Official basis:
  `TestExtrude.c`, `TestSect.c`, `Ug3dSection.c`, `tkuse_Creo10000.pdf`

Future custom shapes should extend this topology layer, not create a new sketch submission path.

## Equation Curve Interface Contract

Future agents should treat equation-driven datum curve creation as a packaged ready interface:

- `create_equation_curve`
  Use when the user wants:
  create a datum curve feature from a parameter equation, typically as a later sweep trajectory.
  Queue form:
  `action=create_equation_curve;name={feature_name};radius={R};length={L};pitch={p};param_min={a};param_max={b}[;csys={csys_name}]`
  Stable defaults:
  `csys=PRT_CSYS_DEF`, `radius=0.7`, `length=4.5`, `pitch=0.3`, `param_min=0.0`, `param_max=1.0`
  Stable equation rule:
  1. replace `R/L/p` with numeric text before API write
  2. keep `t` as the only variable
  3. write one complete multiline `wstring` into `PRO_E_CRV_ENTER_EQUATION`
  4. use `*360` in the angular term for `cos/sin`
  Current stable expression:
  `x=0.7000*cos((2*pi*4.5000/0.3000)*t*360)`
  `y=0.7000*sin((2*pi*4.5000/0.3000)*t*360)`
  `z=4.5000*t`
  Current stable creation rule:
  attempt hand-built public tree first, then XML fallback via `ProElemtreeFromXMLCreate(...)`
  Official basis:
  `ProDtmCrv.h`, `ProElement.h`

## Equation Curve Sweep Interface Contract

Future agents should treat equation-curve-driven sweep as a packaged interface:

- `create_equation_curve_sweep`
  Use when the user wants:
  create a sweep feature that reuses the previously created equation-curve feature as trajectory.
  Queue form:
  `action=create_equation_curve_sweep;operation={add|cut};profile={profile};radius={R}[;place_ref={plane}][;orient_ref={plane}][;pivot_ref={plane}][;flip={0|1}]`
  Stable defaults:
  `operation=cut`, `profile=triangle`, `radius=0.1495`, `place_ref=TOP`, `orient_ref=RIGHT`, `pivot_ref=FRONT`, `flip=0`
  Parameter rule:
  1. `trajectory_curve_feature_id` is implicit from the most recent `create_equation_curve`
  2. internal code must resolve that feature id to a curve geomitem selection, not use the feature selection directly
  3. `operation=add` maps to `PRO_FEAT_PROTRUSION + PRO_SWEEP_MATERIAL_ADD`
  4. `operation=cut` maps to `PRO_FEAT_CUT + PRO_SWEEP_MATERIAL_REMOVE`
  Official basis:
  `ProSweep.h`, `UgCreoSweepCreate.c`

Future agents should treat standalone sketch creation as a separate packaged capability, not as an accidental side-effect of extrusion:

- `create_plane_rectangle_sketch`
  Use when the user wants:
  create new datum planes first, then create a rectangle sketch on those planes, but do not extrude yet.
  Queue form:
  `action=create_plane_rectangle_sketch;profile=rectangle;reference={place_plane};offset={d1};orient_reference={orient_plane};orient_offset={d2};length={L};width={W}`
  Semantics:
  1. create the placement datum plane
  2. create the orientation datum plane
  3. create the rectangle sketch feature on those planes
  4. stop before protrusion
  Current stable profile:
  `profile=rectangle`
  Official basis:
  `UgDatumCreate.c`, `TestDtmPln.c`, `SketchFeatureCreate.c`

## Secondary Feature Interface Contract

Future agents should treat the following feature interfaces as the current executable secondary-feature set in this project:

- `create_centered_through_hole`
  Queue form:
  `action=create_centered_through_hole;diameter={D}`
  Semantics:
  create a centered straight through-hole on the active solid.
  Official basis:
  `UgHoleCreate.c`

- `create_centered_slot_cut`
  Queue form:
  `action=create_centered_slot_cut;slot_length={L};slot_width={W}`
  Semantics:
  create a centered slot cut on the active solid.
  Official basis:
  `SketchFeatureCreate.c`, `TestExtrude.c`, `UgSktExtrusionCut.c`

- `create_primary_round`
  Queue form:
  `action=create_primary_round;radius={R}`
  Semantics:
  collect the current primary candidate edges and create a round feature.
  Official basis:
  `UgEdgeRoundCreate.c`, `UgRoundTemplate.c`

- `create_secondary_slot_cut`
  Queue form:
  `action=create_secondary_slot_cut;slot_length={L};slot_width={W}`
  Semantics:
  apply an additional centered slot-cut pass using the same stable slot pipeline.

- `create_secondary_round`
  Queue form:
  `action=create_secondary_round;radius={R}`
  Semantics:
  apply an additional round pass using the same stable round pipeline.

- `save_current_model`
  Queue form:
  `action=save_current_model;suggestedName={name}`
  Compatibility alias:
  `action=save_model;suggestedName={name}`

## Examples

### 1) 长方体

Input:

> 做一个长120宽80高20的长方体

Plan:

```txt
action=create_part;name=demo_block
action=create_block;length=120;width=80;height=20
action=save_model;suggestedName=demo_block
```

### 2) 圆柱

Input:

> 做一个直径40高80的圆柱

Plan:

```txt
action=create_part;name=demo_cylinder
action=create_cylinder;diameter=40;height=80
action=save_model;suggestedName=demo_cylinder
```

### 3) U 型支架

Input:

> 做一个长140宽90高22的U型支架

Plan:

```txt
action=create_part;name=demo_bracket
action=create_bracket;length=140;width=90;height=22
action=save_model;suggestedName=demo_bracket
```

If the user explicitly asks for reinforcement, the planner can switch to an experimental ribs variant:

```txt
action=create_bracket;length=140;width=90;height=22;ribs=1
```

Current mainline bracket rib route:

```txt
action=create_bracket;length=140;width=90;height=22;ribs=3
```

### 4) New Plane + Extrude

Input:

> 先新建两个偏移平面，再在新平面上画矩形拉伸

Plan:

```txt
action=create_plane_sketch_extrude;profile=rectangle;reference=FRONT;offset=6.000;orient_reference=TOP;orient_offset=10.000;length=80.000;width=50.000;height=20.000
```

### 4b) New Plane + Sketch Only

```txt
action=create_plane_rectangle_sketch;profile=rectangle;reference=FRONT;offset=6.000;orient_reference=TOP;orient_offset=10.000;length=80.000;width=50.000
```

### 5) Hole

```txt
action=create_centered_through_hole;diameter=8.000
```

### 6) Slot Cut

```txt
action=create_centered_slot_cut;slot_length=30.000;slot_width=10.000
```

### 7) Round

```txt
action=create_primary_round;radius=2.000
```

### 8) Save

```txt
action=save_current_model;suggestedName=demo_result
```

## Source Files

- [creo_nl_orchestrator.js](/C:/Users/诸卓成/Documents/Playground/creo_nl_orchestrator.js)
- [codex_toolkit_bridge.c](/C:/Users/诸卓成/Documents/Playground/toolkit_app/src/codex_toolkit_bridge.c)
- [HUBBLE_INTEGRATION.md](/C:/Users/诸卓成/Documents/Playground/toolkit_app/HUBBLE_INTEGRATION.md)
- [knowledge_base README](/C:/Users/诸卓成/Documents/Playground/toolkit_app/knowledge_base/README.md)
