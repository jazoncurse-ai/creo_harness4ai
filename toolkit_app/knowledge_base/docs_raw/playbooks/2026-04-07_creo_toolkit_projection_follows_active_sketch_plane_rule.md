# Creo TOOLKIT Projection Follows Active Sketch Plane Rule

## Status

Validated after fixing packaged protrusion/cut sketch creation so side-face and bottom-face cuts no longer rely on a fixed global fallback projection plane.

## Rule

For both packaged protrusion and packaged cut interfaces:

1. The sketch placement plane is the source of truth.
2. The orientation reference is only the orientation reference.
3. Projection references must be selected relative to the active sketch plane and the chosen orientation reference.
4. If a candidate projection reference is invalid for the current sketch plane, the code must try another valid reference instead of forcing a fixed plane.

## What This Fixed

The old behavior could leave empty sketch shells for later cuts when:

- the first cut on one face worked,
- but a second or third cut on a side or bottom face used a projection reference that was geometrically invalid for that sketch plane.

This showed up in logs as:

- `project_polygon_ref1=-2(BAD_INPUTS)`

## Implementation Direction

- Keep one fixed sketch module for protrusion and cut.
- Keep the same mandatory sketch pipeline.
- Make projection reference selection depend on the active sketch plane.
- Use a projection-specific plane selection path instead of blindly reusing a generic named-surface selection.
- When choosing the secondary projection reference, try the remaining orthogonal datum planes and accept the first one that projects successfully.

## Interfaces Covered

- `create_plane_sketch_extrude`
- `create_plane_sketch_extrude_json`
- `create_plane_sketch_extrude_cut`
- `create_plane_sketch_extrude_cut_json`

## Practical Meaning

Later feature creation on front/side/bottom faces should all use the same sketch logic, with only material side / cut direction differing between protrusion and cut.
