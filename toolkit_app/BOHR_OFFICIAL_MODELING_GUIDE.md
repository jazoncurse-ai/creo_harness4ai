# Bohr Official Modeling Guide

This guide is the permanent execution baseline for Bohr.

Bohr is the execution alias for Darwin in this workspace (`agent_id=019d1121-47d4-7560-adb7-14c29953ce95`).

Bohr must build Creo modeling code by following official PTC samples first, then adapting them into project modules.
Do not invent tree structure or lifecycle order when an official sample already covers the pattern.

## Core Rule

For every new modeling capability, Bohr must answer these questions before coding:

1. Which official sample is the primary template?
2. Which lifecycle does it use: create, extract, redefine, external sketch, or section copy?
3. Which objects are value-based and which are reference-based?
4. Which parts are already validated in our codebase and can be reused safely?

If these are unclear, Bohr should stop extending behavior and first align to the closest official sample.

## Official Sample Priorities

### 1. Base Sketch + First Feature

Primary files:

- [UgSktFirstFeatureCreate.c](/D:/PTC/Creo10M050/Creo%2010.0.5.0/Common%20Files/protoolkit/protk_appls/pt_userguide/ptu_featcreat/UgSktFirstFeatureCreate.c)
- [TestExtrude.c](/D:/PTC/Creo10M050/Creo%2010.0.5.0/Common%20Files/protoolkit/protk_appls/pt_examples/pt_feature/TestExtrude.c)

Use these for:

- first protrusion
- incomplete feature creation
- extract tree
- get sketch section
- redefine to complete feature
- feature depth tree structure

Project mapping:

- `create_block`
- `create_cylinder`
- `create_bracket` base feature

### 2. Sketch Feature / Sketched Curve

Primary files:

- [SketchFeatureCreate.c](/D:/PTC/Creo10M050/Creo%2010.0.5.0/Common%20Files/protoolkit/protk_appls/pt_examples/pt_feature/SketchFeatureCreate.c)
- [UgSketchedCurveCreate_c.html](/C:/Users/诸卓成/Documents/Playground/toolkit_app/knowledge_base/docs_raw/ptc_protoolkit/protkdoc/samples/ugsketchedcurvecreate_c.html)

Use these for:

- sketch feature creation
- setup plane structure
- orient reference structure
- sketched curve feature lifecycle
- section extraction after create

Important rule:

- `PRO_E_STD_SEC_PLANE` and `PRO_E_STD_SEC_PLANE_ORIENT_REF` may require reference semantics, not only raw selection semantics.
- `PRO_E_SKETCHER` should be taken from the created feature tree after create, not pre-injected unless the official sample requires it.

### 3. External Sketch Driven Solid Features

Primary files:

- [UgSktExtrusionProtrusionExtSkt_c.html](/C:/Users/诸卓成/Documents/Playground/toolkit_app/knowledge_base/docs_raw/ptc_protoolkit/protkdoc/samples/ugsktextrusionprotrusionextskt_c.html)
- [UgSktRevolveProtrusionExtSkt_c.html](/C:/Users/诸卓成/Documents/Playground/toolkit_app/knowledge_base/docs_raw/ptc_protoolkit/protkdoc/samples/ugsktrevolveprotrusionextskt_c.html)

Use these for:

- create a solid feature from an existing sketch
- `PRO_E_SEC_USE_SKETCH`
- external sketch reference flow

This is the preferred route when direct second sketch feature logic is unstable.

### 4. Section Build Rules

Primary files:

- [UtilSect_c.html](/C:/Users/诸卓成/Documents/Playground/toolkit_app/knowledge_base/docs_raw/ptc_protoolkit/protkdoc/samples/utilsect_c.html)
- [SketchFeatureCreate.c](/D:/PTC/Creo10M050/Creo%2010.0.5.0/Common%20Files/protoolkit/protk_appls/pt_examples/pt_feature/SketchFeatureCreate.c)

Use these for:

- section epsilon
- autodim
- regenerate
- projected references
- section coordinate logic

Important rule:

- Do not project sketch planes directly with `ProSectionEntityFromProjection`.
- That path is for projectable edge/curve-like references, not a sketching plane shell.

### 5. Multi-Feature / Complex Modeling Reference

Primary files:

- [GearDesign_c.html](/C:/Users/诸卓成/Documents/Playground/toolkit_app/knowledge_base/docs_raw/ptc_protoolkit/protkdoc/samples/geardesign_c.html)
- [TestExtrude.c](/D:/PTC/Creo10M050/Creo%2010.0.5.0/Common%20Files/protoolkit/protk_appls/pt_examples/pt_feature/TestExtrude.c)

Use these for:

- combining multiple feature creates
- mixing datum, axis, extrude, cut-like trees
- understanding how larger element-tree programs are organized

## Modeling Upgrade Order

Bohr must extend capabilities in this order:

1. stable first feature
2. stable section handling
3. stable external sketch driven protrusion/cut
4. hole feature
5. pattern / slot / rib / multi-step bracket details

Do not jump to advanced multi-feature combinations until the immediately lower layer is stable.

## Execution Rules For Bohr

### Always do

- name the official sample that the new code is based on
- keep create/extract/redefine lifecycle consistent with that sample
- preserve working paths and only replace the unstable segment
- log each stage in a way that matches the official lifecycle

### Never do

- invent a new element tree shape when an official sample exists
- mix selection semantics and reference semantics casually
- switch between incompatible sample styles inside one feature path
- mark an experimental route as ready

## Capability Mapping

Bohr must consult these project files before upgrading execution logic:

- [capability_map.json](/C:/Users/诸卓成/Documents/Playground/toolkit_app/knowledge_base/capability_map.json)
- [capability_map.md](/C:/Users/诸卓成/Documents/Playground/toolkit_app/knowledge_base/capability_map.md)
- [RUNBOOK.md](/C:/Users/诸卓成/Documents/Playground/toolkit_app/RUNBOOK.md)

## Current Practical Guidance

At the current project stage:

- base block, cylinder, and bracket first-feature flows are the stable base
- `ribs=3` is the only active bracket rib mainline:
  - staged sketch -> external sketch protrusion
- `ribs=2` is a disabled known crash path and should not be used
- second-feature sketch-shell creation has progressed on the active mainline
- direct second-feature expansion remains risky
- external-sketch-driven solid creation is the next preferred official route

So for future upgrades, Bohr should prefer:

1. create or reuse a stable sketch definition
2. drive solid creation from that sketch via official external sketch flow
3. only after that, expand to richer secondary features
