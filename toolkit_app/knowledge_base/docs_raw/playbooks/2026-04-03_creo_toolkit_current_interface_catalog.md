# 2026-04-03 Creo TOOLKIT Current Interface Catalog

## Purpose

List the current executable interfaces that future agents can call directly in this project.

Only include interfaces that are already wired into the bridge or explicitly preserved as compatibility aliases.

## Current Ready Interfaces

### Bootstrap and analysis

- `action=create_part;name={part_name};`
- `action=analyze_current_solid;`

### Datum planes

- `action=create_plane_offset_datum_plane;reference={plane_name};offset={d};`
- `action=create_origin_datum_plane;axis=FRONT/TOP/RIGHT;offset={d};`
- `action=create_datum_plane;mode=plane;reference={plane_name};offset={d};`
- `action=create_two_offset_planes;reference={plane_name};offset1={d1};offset2={d2};`

### Base solids

- `action=create_rect_block;length={L};width={W};height={H};`
- `action=create_block;length={L};width={W};height={H};`
- `action=create_circular_base;diameter={D};height={H};`
- `action=create_cylinder;diameter={D};height={H};`
- `action=create_u_bracket;length={L};width={W};height={H};ribs={0|1|3};`
- `action=create_bracket;length={L};width={W};height={H};ribs={0|1|3};`
- `action=create_phone_body;length={L};width={W};thickness={T};camera_length={CL};camera_width={CW};camera_height={CH};`
- `action=create_phone;length={L};width={W};thickness={T};camera_length={CL};camera_width={CW};camera_height={CH};`

### Sketch-first protrusion on new planes

- `action=create_plane_sketch_extrude;profile=rectangle;reference={place_plane};offset={d1};orient_reference={orient_plane};orient_offset={d2};length={L};width={W};height={H};`
- `action=create_plane_sketch_extrude_cut;profile=rectangle;reference={place_plane};offset={d1};orient_reference={orient_plane};orient_offset={d2};length={L};width={W};height={H};direction={side_one|side_two};material_side={side_one|side_two};`
- `action=create_plane_sketch_extrude_json;reference={place_plane};offset={d1};orient_reference={orient_plane};orient_offset={d2};height={H};profile_json_file={abs_path};`
- `action=create_plane_sketch_extrude_cut_json;reference={place_plane};offset={d1};orient_reference={orient_plane};orient_offset={d2};height={H};profile_json_file={abs_path};direction={side_one|side_two};material_side={side_one|side_two};`
- `action=create_block_on_new_planes;reference={place_plane};offset={d1};orient_reference={orient_plane};orient_offset={d2};length={L};width={W};height={H};`

### Cut-region defaults

- `direction`
  Controls the blind-cut depth direction.
- `material_side`
  Controls which side of the closed sketch loop is removed.
- Packaged default:
  `material_side` stays on the closed-sketch interior side unless a caller explicitly overrides it.

### Secondary features

- `action=create_centered_through_hole;diameter={D};`
- `action=create_through_hole;diameter={D};`
- `action=create_centered_slot_cut;slot_length={L};slot_width={W};`
- `action=cut_slot;slot_length={L};slot_width={W};`
- `action=create_secondary_slot_cut;slot_length={L};slot_width={W};`
- `action=cut_slot_secondary;slot_length={L};slot_width={W};`
- `action=create_primary_round;radius={R};`
- `action=round_edge;radius={R};`
- `action=create_secondary_round;radius={R};`
- `action=round_edge_secondary;radius={R};`

### Save

- `action=save_current_model;suggestedName={name};`
- `action=save_model;suggestedName={name};`

## Official Basis

- `UgDatumCreate.c`
- `TestDtmPln.c`
- `UgSktFirstFeatureCreate.c`
- `SketchFeatureCreate.c`
- `TestExtrude.c`
- `UgHoleCreate.c`
- `UgEdgeRoundCreate.c`
- `UgRoundTemplate.c`

## Scope Note

Do not promote `chamfer_edge` to ready until its execution path is actually wired and validated in Creo, even though official sample material exists locally.
