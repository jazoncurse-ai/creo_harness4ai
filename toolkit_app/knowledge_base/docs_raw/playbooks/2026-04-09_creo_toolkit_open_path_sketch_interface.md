# Creo TOOLKIT Open Path Sketch Interface

## Status

Validated in current-model sketch creation.

## Canonical Action

`create_helical_seed_sketches_json`

Queue form:

```txt
action=create_helical_seed_sketches_json;path_json_file={abs_path}[;profile_json_file={abs_path}]
```

## Stable Scope

- Create a current-model sketch feature from split ordinary sketch JSON.
- The path sketch may remain open.
- Current validated minimal case: one line in the path sketch.

## Official Basis

- `TestExtrude.c`
- `TestSect.c`
- `Ug3dSection.c`
- `tkuse_Creo10000.pdf`

## Fixed Pipeline

1. Create an incomplete sketch feature on named sketch/orientation planes.
2. Get the feature-owned `PRO_E_SKETCHER` section.
3. Keep Intent Manager off for this section path.
4. Project stable references into the active section.
5. Add open-path geometry entities to the feature-owned section.
6. Add an explicit `PRO_TK_DIM_LINE` driving dimension for the first line.
7. Add location dimensions from projected references.
8. Run `ProSectionAutodim`.
9. Run `ProSectionRegenerate`.
10. Validate `ProSectionShapeGet`.
11. Write back and redefine the sketch feature.

## Failure-Avoidance Rules

- Do not use the old `manual dims + solve only` route as the mainline.
- Do not skip the explicit first-line length dimension.
- Log section coordinates and line length before any degeneracy rejection.
- If `Intent Manager` is on, switch it off before calling `Solve`, `Autodim`, or `Regenerate`.
- If `ProSectionShapeGet` returns `PRO_SECSHAPE_EMPTY`, stop before further redefine experiments.

## Current Debug Signals

- `section_intent_manager_mode=...`
- `helical_path_seed_split_line_section_coords=...`
- `add_manual_line_length_dim`
- `helical_path_seed_split_autodim_section`
- `helical_path_seed_split_regenerate_section`
- `helical_path_seed_split_validate_shape_result`

## Notes

- The standalone `.sec` route is useful for experimentation, but it is not the canonical current-model sketch path.
- The current validated mainline is feature-owned section population plus `Autodim + Regenerate`.
