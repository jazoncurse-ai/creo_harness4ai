# Bohr Complex Model Implementation Brief

This brief defines one official-sample-backed multi-feature model path for low-risk execution-layer rollout.

## Target Model

Representative model: mounting bracket with:

1. base bracket body
2. one secondary protrusion driven by an external sketch
3. one through-hole feature

This model is chosen because it spans the three immediate stabilization layers:

- base feature
- secondary feature
- hole

while still allowing each step to map to a clear official sample.

## Official Sample Mapping

### Feature 1: Base Bracket Body

- Module: base feature extrude
- Official primary template:
  - `UgSktFirstFeatureCreate.c`
  - `TestExtrude.c`
- Current status: `ready`
- Role:
  - create first protrusion
  - create -> extract -> redefine lifecycle
  - stable depth tree

### Feature 2: Secondary Protrusion From External Sketch

- Module: section/sketch + base feature extrude
- Official primary template:
  - `UgSktExtrusionProtrusionExtSkt.c` / ext-skt sample route
  - `SketchFeatureCreate.c` for stable sketch context creation
- Current status: `experimental`
- Role:
  - create or reuse a stable sketch definition first
  - drive second solid feature from external sketch
  - avoid unstable direct second protrusion create route

### Feature 3: Through Hole

- Module: hole
- Official primary template:
  - `UgHoleCreate.c`
- Current status: `planned`
- Role:
  - add one validated hole after the secondary protrusion path is stable

## Safest Build Order

1. Create part / activate clean `PART`
2. Create base bracket body
3. Validate model state after base body
4. Create stable sketch or external sketch definition for secondary feature
5. Validate sketch context before using it
6. Create external-sketch-driven protrusion
7. Validate resulting solid feature
8. Add through hole
9. Validate hole result
10. Save model

Rationale:

- Do not mix unstable second-feature direct-create experiments into the main path
- External-sketch flow is the preferred official route for follow-on solids
- Hole comes only after the host solid topology is stable

## Validation Checkpoints

### Checkpoint A: After Base Bracket

- Expected:
  - feature create succeeds
  - no crash
  - model save succeeds
  - base feature is visible in model tree
- Rollback point:
  - keep current `create_bracket` as the stable fallback

### Checkpoint B: After Sketch Context Creation

- Expected:
  - sketch feature create succeeds
  - extract succeeds
  - section handle is retrievable
  - section autodim/regenerate succeeds
- Rollback point:
  - stop before creating secondary solid
  - preserve sketch-only artifact or abort secondary branch cleanly

### Checkpoint C: After External-Sketch Protrusion

- Expected:
  - external sketch reference resolves correctly
  - second protrusion succeeds
  - no instability in save/regenerate
- Rollback point:
  - keep base bracket
  - disable external-sketch feature path behind explicit experimental flag

### Checkpoint D: After Hole

- Expected:
  - hole feature create succeeds
  - placement and diameter are valid
  - no follow-on regeneration failure
- Rollback point:
  - keep base + secondary protrusion
  - gate hole behind separate feature flag

## Stable vs Experimental Split

### Stable Path

- part bootstrap
- base bracket body
- save model

### Experimental Path

- staged sketch context for follow-on feature
- external-sketch-driven secondary protrusion
- hole integration after secondary protrusion

Rule:

- Stable path remains callable even if experimental path is disabled.

## Top Integration Risks

### Selection/Reference

- Risk:
  - external sketch and hole placement depend on correct reference ownership
- Isolation:
  - validate all selections against current solid before feature create

### Section/Sketch

- Risk:
  - section regenerate failures after geometry injection
- Isolation:
  - require epsilon + autodim + regenerate checkpoint before using sketch downstream

### Secondary Feature

- Risk:
  - direct second-feature create remains unstable in current environment
- Isolation:
  - do not use direct second protrusion path in the main route
  - prefer external sketch route only

## Recommended Execution Plan

### Phase 1

- Keep `create_bracket` as the stable first-feature entry
- Harden sketch context creation until checkpoint B is consistently green

### Phase 2

- Implement external-sketch-driven protrusion from official ext-skt sample
- Treat this as `experimental` until checkpoint C is consistently green

### Phase 3

- Add hole from `UgHoleCreate.c`
- Keep it isolated behind its own experimental gate until checkpoint D is green

## Integration Contract For Future Work

Every change in this model path must report:

1. official sample used
2. module touched
3. integration risk
4. rollback point
5. capability label: `ready` / `experimental` / `planned`
