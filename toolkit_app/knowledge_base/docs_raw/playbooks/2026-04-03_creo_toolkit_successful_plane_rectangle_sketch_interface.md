# 2026-04-03 Creo TOOLKIT Successful Plane Rectangle Sketch Interface

## Purpose

Package standalone sketch creation as a stable interface so later agents can create a sketch first and decide later whether to extrude, cut, or reuse it.

## Interface

```txt
action=create_plane_rectangle_sketch;profile=rectangle;reference=FRONT;offset=6.000;orient_reference=TOP;orient_offset=10.000;length=80.000;width=50.000;
```

## Semantics

1. Create the placement datum plane from the named reference.
2. Create the orientation datum plane from the named reference.
3. Create the rectangle sketch feature on those new planes.
4. Stop before protrusion.

## Stable Scope

- Current stable profile: `rectangle`
- Internal temporary plane names:
  - `CDEX_SKETCH_PLACE_ONLY`
  - `CDEX_SKETCH_ORIENT_ONLY`

## Official Basis

- `UgDatumCreate.c`
- `TestDtmPln.c`
- `SketchFeatureCreate.c`

## Rules

- Treat sketch creation as an independent capability.
- Do not force extrusion when the user only asked for sketch creation.
- For rectangle sketches, projection references may still be required before autodim and regenerate.
