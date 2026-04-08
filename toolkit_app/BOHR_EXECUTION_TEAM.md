# Bohr Execution Team

This document defines the high-efficiency execution-layer team structure for the Creo AI modeling system.

Bohr is the execution alias for Darwin in this workspace (`agent_id=019d1121-47d4-7560-adb7-14c29953ce95`).

Bohr is the execution-layer lead and final integrator.
Bohr does not need to personally implement every capability end-to-end.
Bohr is responsible for assembling a sample-backed modeling capability library from focused modules.

## Team Goal

Build a modular Creo execution layer that can safely serve:

- Hubble front-end and hot-reload host
- Bernoulli natural-language planner
- future multi-step AI modeling requests

The execution layer must be:

- official-sample-first
- modular
- diagnosable
- rollback-friendly

## Leadership Rule

Bohr owns final integration.

Bohr must:

- assign each change to a modeling module
- name the official sample baseline for that module
- accept only validated module behavior into the main execution path
- keep stable capabilities available while experimental routes stay isolated

## Module Split

### 1. Selection And Reference Module

Responsibility:

- `ProSelection`
- `ProReference`
- surface / datum / plane ownership checks
- model-item lookup and reference conversion
- setup-plane compatible reference preparation

Primary official references:

- [SketchFeatureCreate.c](/D:/PTC/Creo10M050/Creo%2010.0.5.0/Common%20Files/protoolkit/protk_appls/pt_examples/pt_feature/SketchFeatureCreate.c)
- [UgSketchedCurveCreate_c.html](/C:/Users/诸卓成/Documents/Playground/toolkit_app/knowledge_base/docs_raw/ptc_protoolkit/protkdoc/samples/ugsketchedcurvecreate_c.html)

### 2. Section And Sketch Module

Responsibility:

- section allocation
- section references
- rectangle / circle / profile construction
- autodim / epsilon / regenerate
- sketch feature tree support

Primary official references:

- [UtilSect_c.html](/C:/Users/诸卓成/Documents/Playground/toolkit_app/knowledge_base/docs_raw/ptc_protoolkit/protkdoc/samples/utilsect_c.html)
- [SketchFeatureCreate.c](/D:/PTC/Creo10M050/Creo%2010.0.5.0/Common%20Files/protoolkit/protk_appls/pt_examples/pt_feature/SketchFeatureCreate.c)

### 3. Base Feature Module

Responsibility:

- first feature protrusion
- base extrude and revolve
- create -> extract -> redefine lifecycle
- depth tree handling

Primary official references:

- [UgSktFirstFeatureCreate.c](/D:/PTC/Creo10M050/Creo%2010.0.5.0/Common%20Files/protoolkit/protk_appls/pt_userguide/ptu_featcreat/UgSktFirstFeatureCreate.c)
- [TestExtrude.c](/D:/PTC/Creo10M050/Creo%2010.0.5.0/Common%20Files/protoolkit/protk_appls/pt_examples/pt_feature/TestExtrude.c)

Current mapped capabilities:

- `create_block`
- `create_cylinder`
- `create_bracket` base body

### 4. Secondary Feature Module

Responsibility:

- hole
- slot
- external-sketch-driven protrusion/cut
- safe multi-step follow-on features

Primary official references:

- [UgSktExtrusionProtrusionExtSkt_c.html](/C:/Users/诸卓成/Documents/Playground/toolkit_app/knowledge_base/docs_raw/ptc_protoolkit/protkdoc/samples/ugsktextrusionprotrusionextskt_c.html)
- [UgSktRevolveProtrusionExtSkt_c.html](/C:/Users/诸卓成/Documents/Playground/toolkit_app/knowledge_base/docs_raw/ptc_protoolkit/protkdoc/samples/ugsktrevolveprotrusionextskt_c.html)
- [UgHoleCreate_c.html](/C:/Users/诸卓成/Documents/Playground/toolkit_app/knowledge_base/docs_raw/ptc_protoolkit/protkdoc/samples/ugholecreate_c.html)

Execution rule:

- prefer external-sketch flow when direct second-feature create is unstable

### 5. Pattern And Refinement Module

Responsibility:

- pattern
- round
- chamfer
- repeated detail features

Primary official references:

- [GearDesign_c.html](/C:/Users/诸卓成/Documents/Playground/toolkit_app/knowledge_base/docs_raw/ptc_protoolkit/protkdoc/samples/geardesign_c.html)
- [TestExtrude.c](/D:/PTC/Creo10M050/Creo%2010.0.5.0/Common%20Files/protoolkit/protk_appls/pt_examples/pt_feature/TestExtrude.c)

### 6. Logging And Validation Module

Responsibility:

- lifecycle stage logging
- queue diagnostics
- crash boundary reduction
- rollback markers
- stable/experimental capability labeling

Primary project references:

- [RUNBOOK.md](/C:/Users/诸卓成/Documents/Playground/toolkit_app/RUNBOOK.md)
- [AGENT_PIPELINE.md](/C:/Users/诸卓成/Documents/Playground/toolkit_app/AGENT_PIPELINE.md)

## Integration Contract

Every execution-layer change must declare:

1. module name
2. official sample baseline
3. capability affected
4. stable or experimental status
5. rollback point

Bohr must reject changes that do not identify these five items.

## Delivery Flow

The efficient system flow is:

1. Hubble receives the prompt or front-end input
2. Bernoulli translates it into the action protocol
3. Bohr routes each action to the matching execution module
4. Bohr integrates, validates, and returns execution results

```mermaid
flowchart LR
    A["Hubble\nfront-end + hot reload"] --> B["Bernoulli\nnatural language -> action protocol"]
    B --> C["Bohr\nexecution lead + integration"]
    C --> D["Selection/Reference"]
    C --> E["Section/Sketch"]
    C --> F["Base Feature"]
    C --> G["Secondary Feature"]
    C --> H["Pattern/Refine"]
    C --> I["Logging/Validation"]
    D --> J["Creo model result"]
    E --> J
    F --> J
    G --> J
    H --> J
    I --> J
```

## Efficiency Rules

- keep stable capabilities callable while experimental modules are isolated behind explicit flags
- solve one lifecycle boundary at a time
- upgrade by module, not by one giant mixed patch
- prefer reuse of validated module helpers over ad hoc feature-specific code
- do not block Hubble and Bernoulli on unfinished experimental modeling routes

## Immediate Priority Order

1. harden `selection/reference`
2. harden `section/sketch`
3. keep `base feature` stable
4. unlock `external sketch driven secondary feature`
5. then add `hole`, `slot`, and `pattern`

This is the official efficiency-first deployment baseline for future execution-layer work.
