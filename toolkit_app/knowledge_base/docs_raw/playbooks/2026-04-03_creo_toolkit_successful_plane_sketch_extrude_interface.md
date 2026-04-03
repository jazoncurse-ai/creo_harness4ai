# 2026-04-03 Creo TOOLKIT Successful Plane Sketch Extrude Interface

## Purpose

Package the stable "new datum planes + sketch-first protrusion" path as a reusable interface that future agents can call directly.

## Interface

Preferred action:

```txt
action=create_plane_sketch_extrude;profile=rectangle;reference=FRONT;offset=6.000;orient_reference=TOP;orient_offset=10.000;length=80.000;width=50.000;height=20.000;
```

Compatibility alias:

```txt
action=create_block_on_new_planes;reference=FRONT;offset=6.000;orient_reference=TOP;orient_offset=10.000;length=80.000;width=50.000;height=20.000;
```

## Semantics

1. Create a placement datum plane from the named planar reference.
2. Create an orientation datum plane from the named planar reference.
3. Create the sketch on those new planes.
4. Use external sketch protrusion to generate the first feature.

## Stable Scope

- Current stable profile: `rectangle`
- Placement/orientation planes are named internally as:
  - `CDEX_EXTRUDE_PLACE`
  - `CDEX_EXTRUDE_ORIENT`

## Official Basis

- `UgDatumCreate.c`
- `TestDtmPln.c`
- `UgSktFirstFeatureCreate.c`
- `SketchFeatureCreate.c`
- `TestExtrude.c`

## Important Failure-Avoidance Rules

- Do not skip the official datum-plane creation structure before sketch placement.
- Do not revert to internal-sketch extrusion for this route.
- For sketches on newly created offset planes, projection references may be required before autodim/regenerate, otherwise Creo can accept the feature shell but leave the sketch empty.
- Future expansions must still start from the same packaged interface; add new `profile` values only after they are validated in Creo.
