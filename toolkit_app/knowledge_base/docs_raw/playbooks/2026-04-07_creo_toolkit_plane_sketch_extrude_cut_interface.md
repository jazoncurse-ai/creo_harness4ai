# 2026-04-07 Creo TOOLKIT Plane Sketch Extrude Cut Interface

## Canonical Action

`action=create_plane_sketch_extrude_cut;profile=rectangle;reference={place_plane};offset={d1};orient_reference={orient_plane};orient_offset={d2};length={L};width={W};height={H};`

## Stable Scope

- create a placement datum plane from a named planar reference
- use an existing named plane directly as the sketch orientation reference
- build a rectangle sketch on the new placement plane
- execute an external-sketch extrude cut

Current packaged profile:

- `rectangle`

## Official Basis

- `UgDatumCreate.c`
- `TestDtmPln.c`
- `SketchFeatureCreate.c`
- `TestExtrude.c`
- `UgSktExtrusionCut.c`

## Mandatory Sketch Rule

This interface must keep the fixed sketch pipeline:

1. select sketch plane
2. select orientation reference plane
3. project stable references
4. add profile geometry
5. autodim
6. regenerate
7. write section back
8. redefine sketch feature

Only after that may the bridge call the external sketch cut feature creator.

## Packaging Rule

This interface is the cut-side symmetric pair of:

- `create_plane_sketch_extrude`

Future agents should prefer this canonical action instead of trying to reuse:

- `create_centered_slot_cut`

when the request explicitly requires:

- new datum planes
- a plane-scoped sketch
- then a generic rectangular extrude cut

## Example

```txt
action=create_plane_sketch_extrude_cut;profile=rectangle;reference=FRONT;offset=6.000;orient_reference=TOP;orient_offset=10.000;length=40.000;width=20.000;height=10.000;
```
