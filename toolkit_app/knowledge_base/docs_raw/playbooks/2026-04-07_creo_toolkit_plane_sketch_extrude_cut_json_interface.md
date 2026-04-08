# Creo TOOLKIT `create_plane_sketch_extrude_cut_json`

## Canonical action

`action=create_plane_sketch_extrude_cut_json;reference={place_plane};offset={d1};orient_reference={orient_plane};orient_offset={d2};height={H};profile_json_file={abs_path};`

## Purpose

Use this interface when material must be removed by an external sketch whose 2D topology comes from `profile_json`, not from the fixed rectangle cut interface.

## Stable scope

- one new placement datum plane
- existing orientation reference plane
- external sketch cut
- blind cut depth from `height`
- current stable `profile_json` baseline:
  - `brep-2d.v1`
  - outer loop only
  - line edges only

## Official basis

- `UgDatumCreate.c`
- `TestDtmPln.c`
- `SketchFeatureCreate.c`
- `TestExtrude.c`
- `UgSktExtrusionCut.c`

## Fixed sketch rule

This interface must follow the same sketch pipeline as protrusion:

1. placement datum plane
2. orientation reference plane
3. stable projected references
4. add topology-derived section entities
5. autodim
6. regenerate
7. set section back
8. redefine sketch feature
9. external sketch cut

## Failure avoidance

- Do not bypass the fixed sketch module for cut.
- Cut and protrusion should differ only at the final feature creation stage and material-side/depth logic.
- When the placement plane is newly created from a source datum, projection fallback exclusion must use the original source plane name, not only the new feature name.
