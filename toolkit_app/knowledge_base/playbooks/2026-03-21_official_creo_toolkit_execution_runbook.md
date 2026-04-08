# Creo TOOLKIT Official Execution Runbook

This runbook is for execution-layer work only. It distills the official local PTC samples into rules that should be followed when implementing or debugging Creo TOOLKIT feature creation.

Scope:
- local official sample root:
  - `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit`
- primary samples:
  - `pt_examples\pt_feature\TestExtrude.c`
  - `pt_examples\pt_feature\SketchFeatureCreate.c`
  - `pt_userguide\ptu_featcreat\UgSktFirstFeatureCreate.c`
  - `protkdoc\samples\UgSweepCreate_c.html`
  - `protkdoc\samples\UgSketchedCurveCreate_c.html`
  - `protkdoc\samples\UgSktExtrusionProtrusionExtSkt_c.html`
  - `protkdoc\samples\UtilSect_c.html`
  - `protkdoc\samples\TestSelect_c.html`

## 1. Feature Tree Rules

### 1.1 Build only the official minimum tree before create

For each feature type, build only the official skeleton that the sample uses before `ProFeatureWithoptionsCreate(...)`.

Examples:
- sketched curve (`SketchFeatureCreate.c`):
  - `PRO_E_FEATURE_TREE`
  - `PRO_E_FEATURE_TYPE = PRO_FEAT_CURVE`
  - `PRO_E_CURVE_TYPE = PRO_CURVE_TYPE_SKETCHED`
  - `PRO_E_STD_SECTION`
  - `PRO_E_STD_SEC_SETUP_PLANE`
  - `PRO_E_STD_SEC_PLANE`
  - `PRO_E_STD_SEC_PLANE_VIEW_DIR`
  - `PRO_E_STD_SEC_PLANE_ORIENT_DIR`
  - `PRO_E_STD_SEC_PLANE_ORIENT_REF`
- protrusion (`TestExtrude.c`, `UgSktFirstFeatureCreate.c`):
  - protrusion type/form nodes
  - setup plane nodes
  - depth nodes

Do not add `PRO_E_SKETCHER` manually before create unless the official sample for that route does so.

### 1.2 Respect value type semantics

Do not treat all nodes the same.

Official pattern:
- container nodes:
  - `ProElementAlloc(...)`
  - `ProElemtreeElementAdd(...)`
- selection-valued nodes:
  - `PRO_E_STD_SEC_PLANE`
  - `PRO_E_STD_SEC_PLANE_ORIENT_REF`
  - add as selection-valued elements
- int-valued nodes:
  - `PRO_E_STD_SEC_PLANE_VIEW_DIR`
  - `PRO_E_STD_SEC_PLANE_ORIENT_DIR`

If a sample uses a typed add helper or static typed tree, do not replace it with a homemade generic builder unless it is structurally identical.

## 2. Selection, Reference, and Section Rules

### 2.1 Host model selection is not sketch plane selection

`ProFeatureWithoptionsCreate(...)` takes a host model selection.

Official meaning:
- `model_sel` is the part/assembly on which the feature is created
- it is created from:
  - `ProMdlCurrentGet(...)` or a known host solid
  - `ProMdlToModelitem(...)`
  - `ProSelectionAlloc(...)`

Do not pass:
- sketch plane selection
- orient reference selection
- section handle

### 2.2 Surface references must be normalized as official selections

Official `SketchFeatureCreate.c` does not start from an arbitrary selection handle. It starts from `ProSurface`, then builds a normalized selection via `ProUtilCopySelectionSurf(...)`, then copies it for later section work.

Meaning:
- if you already have a selection, that is not automatically equivalent to the official surface-selection path
- setup plane and orient ref should be valid surface selections of the correct host model

### 2.3 Keep separate roles for three things

Do not mix these:
- setup plane selection
- sketch references used to build/project section geometry
- host model selection

They are different objects with different lifetimes.

### 2.4 `PRO_E_STD_SECTION`, `PRO_E_SKETCHER`, and `cur_sec`

Official relationship:
- `PRO_E_STD_SECTION` is the section container
- `PRO_E_SKETCHER` is the element that carries the section handle
- `cur_sec` is the `ProSection` retrieved from `PRO_E_SKETCHER`

Do not:
- treat `PRO_E_STD_SECTION` as the section object
- assume `PRO_E_SKETCHER` exists before create if the sample extracts it after create

## 3. Create / Extract / Redefine Lifecycle

### 3.1 The default safe lifecycle

For official staged routes, the common pattern is:
1. build minimum legal tree
2. `opts[0] = PRO_FEAT_CR_INCOMPLETE_FEAT`
3. `ProFeatureWithoptionsCreate(...)`
4. `ProFeatureElemtreeExtract(...)`
5. find `PRO_E_SKETCHER`
6. get section handle from `PRO_E_SKETCHER`
7. build or copy section
8. set section back if required
9. `opts[0] = PRO_FEAT_CR_DEFINE_MISS_ELEMS`
10. `ProFeatureWithoptionsRedefine(...)`

Do not collapse this into a single overloaded create if the official sample uses the staged form.

### 3.2 Official phased initialization is valid

`UgSweepCreate_c.html` shows an official phased pattern:
- incomplete create
- extract
- incomplete redefine
- extract again
- complete redefine

If a direct create path is unstable, a phased route is more official than inventing a new tree shape.

### 3.3 Non-first-feature differs from first-feature

Official `TestExtrude.c` treats non-first-feature differently:
- it checks whether the model already contains a usable host-feature context
- it uses the path:
  - `PRO_E_STD_SECTION -> PRO_E_SKETCHER`
- first-feature examples may use:
  - `PRO_E_SKETCHER`

Do not reuse first-feature assumptions for second-feature work.

## 4. Section Build Rules

### 4.1 A rectangle is not just four lines

Official `ProUtilSketchSectionBuild(...)` does not do:
- add entities
- regenerate

It does:
1. create sketch references
2. project reference entities into the section
3. derive section coordinate system from projected entities
4. add section entities
5. `ProSectionEpsilonSet(...)`
6. `ProSectionAutodim(...)`
7. `ProSectionRegenerate(...)`

So if regenerate fails after hand-building four lines, the likely missing layer is usually:
- references and projected refs first
- then epsilon and autodim

### 4.2 Projection is for projectable references, not arbitrary planes

Official `ProSectionEntityFromProjection(...)` is used in a path that expects projected linear entities later consumed as `Pro2dLinedef`.

Do not project a plain placement plane selection and expect a usable line entity.

### 4.3 Prefer section copy when create is unstable

If sketched-curve create is unstable, the most official fallback is:
- get a real section from an existing feature using `ProFeatureSectionCopy(...)`
- for a later target feature, extract its `cur_sec`
- copy section data into `cur_sec`
- add refs if needed
- regenerate
- redefine

This path is directly supported by:
- `SketchFeatureCreate.c`
- `UtilSect_c.html`
- `TestExtrude.c`

### 4.4 External sketch is an official route

If internal staged sketch creation is unstable, using an external sketch is also official:
- create the sketch separately
- use `UgSktExtrusionProtrusionExtSkt` style extrude with external sketch

This is more official than inventing a custom shortcut.

## 5. Things That Look Plausible But Crash

Do not do these unless the official sample for the exact route does them:

- manually allocate `PRO_E_STD_SEC_PLANE` as an empty element and then improvise its value shape
- hard-code `PRO_E_STD_SEC_PLANE_ORIENT_DIR` without matching the orient reference semantics
- pass sketch plane selection as `model_sel`
- assume top-level part logic applies unchanged in assembly/external-reference cases
- build a second feature using the first-feature path
- skip extract and try to operate on a not-yet-initialized sketcher handle
- hand-build section geometry and call `ProSectionRegenerate(...)` without official reference/epsilon/autodim preparation
- project a placement plane when the sample expects a projectable edge/curve-like reference
- retry create in loops after a bad-input or native crash without reducing variables

## 6. Recommended Decision Ladder

When implementing, use this order:

1. Match one official sample exactly.
2. If no exact sample exists, combine only adjacent official structures:
   - target feature structure from one sample
   - initialization strategy from another official sample
3. Prefer:
   - section copy
   - external sketch
   - phased create/redefine
4. Only after those work, add task-specific geometry like rib, bracket, hole, or natural-language orchestration.

## 7. Execution Checklist

- Confirm host context:
  - top-level part or valid assembly component path
- Confirm `model_sel` is host model selection
- Confirm setup plane selections are official-quality surface selections
- Confirm tree contains only the official minimum nodes for the route
- Confirm first-feature vs non-first-feature path is correct
- Create with `PRO_FEAT_CR_INCOMPLETE_FEAT`
- Extract tree
- Retrieve `PRO_E_SKETCHER`
- Build or copy section using official path
- Apply epsilon/autodim/regenerate when required
- Redefine with `PRO_FEAT_CR_DEFINE_MISS_ELEMS`
- Stop on first structural error

## 8. Primary Sample Mapping

- `SketchFeatureCreate.c`
  - sketched curve staged create
  - setup plane writing
  - `ProFeatureSectionCopy(...)`
- `TestExtrude.c`
  - non-first-feature protrusion
  - `cur_sec` handling
  - section-copy-into-target pattern
- `UgSktFirstFeatureCreate.c`
  - first-feature create/extract/redefine baseline
- `UgSweepCreate_c.html`
  - official phased initialization strategy
- `UgSketchedCurveCreate_c.html`
  - standalone sketched curve creation
- `UgSktExtrusionProtrusionExtSkt_c.html`
  - protrusion from external sketch
- `UtilSect_c.html`
  - official section build and section copy helpers
- `TestSelect_c.html`
  - official surface-selection normalization

## 9. Recommended Default Path For This Project

Default priority order for future work:

1. exact official path already proven in local runs
2. second-feature protrusion plus section copy
3. external sketch plus protrusion
4. phased create/redefine
5. only then direct custom section construction

If a route crashes natively, step back to the next higher item in this list.
