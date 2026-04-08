# 2026-04-07 Creo TOOLKIT Cut Region Interior Rule

## Purpose

Record the validated packaged rule for sketch-first extrude cuts after the multi-face cut workflow was stabilized in actual Creo runs.

## Canonical Interfaces

- `create_plane_sketch_extrude_cut`
- `create_plane_sketch_extrude_cut_json`

## Official Basis

- `UgSktExtrusionCut.c`
- `ProExtrude.h`
- `SketchFeatureCreate.c`
- `TestExtrude.c`

## Stable Rule

For packaged extrude-cut workflows:

1. `direction` controls the blind-depth direction.
2. `material_side` controls which side of the closed sketch loop is removed.
3. These two controls may not be treated as the same thing.

## Validated Default

- Default cut direction may vary by active face/reference.
- Default cut region must remain the interior side of the closed sketch loop.
- Only override `material_side` explicitly when a validated workflow truly needs the opposite region.

## Failure To Avoid

Do not tie `material_side` to the same heuristic used for `direction`.

That mistake causes:

- the cut to head in the correct depth direction
- but remove the wrong side of the closed profile

## Queue Contract Extension

Packaged cut actions may now include:

- `direction=side_one|side_two`
- `material_side=side_one|side_two`

Examples:

```txt
action=create_plane_sketch_extrude_cut;profile=rectangle;reference=FRONT;offset=0.000;orient_reference=TOP;orient_offset=0.000;length=20.000;width=20.000;height=8.000;direction=side_two;material_side=side_two;
```

```txt
action=create_plane_sketch_extrude_cut_json;reference=RIGHT;offset=40.000;orient_reference=TOP;orient_offset=0.000;height=8.000;profile_json_file=D:\PTC\CodexToolkitBridge\queue\cube_cut_right.json;direction=side_one;material_side=side_two;
```

## Packaging Outcome

Future agents should assume:

- cut direction and cut region are independent parameters
- packaged defaults preserve closed-sketch interior removal
- explicit overrides are allowed, but not required for normal interior cuts
