# Creo TOOLKIT Successful Origin Datum Plane Offset

Date: 2026-04-02

## Intent

Create a new datum plane by using the default part coordinate system origin logic as the reference basis, with an offset distance, and make the path reusable.

Validated result:

- `reference=FRONT` with `offset=6.000` completed successfully.
- Runtime log ended with:
  - `csys_step_create=0(NO_ERROR)`
  - `named_datum_plane_reference=FRONT;offset=6.000`

## Official Basis

Local primary references:

- `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit\protkdoc\samples\TestDtmPln_c.html`
- `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit\protkdoc\samples\UtilTree_c.html`
- `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit\includes\ProDtmPln.h`

Required structure:

1. Main tree contains:
   - `PRO_E_FEATURE_TREE`
   - `PRO_E_FEATURE_TYPE = PRO_FEAT_DATUM`
   - `PRO_E_DTMPLN_CONSTRAINTS`
2. Build one `PRO_E_DTMPLN_CONSTRAINT` subtree separately.
3. Under that constraint subtree add:
   - `PRO_E_DTMPLN_CONSTR_TYPE = PRO_DTMPLN_OFFS`
   - `PRO_E_DTMPLN_CONSTR_REF`
   - `PRO_E_DTMPLN_OFF_CSYS`
   - `PRO_E_DTMPLN_OFF_CSYS_OFFSET`
4. Add the finished constraint subtree back under `PRO_E_DTMPLN_CONSTRAINTS`.
5. Create the feature on the model selection from the current solid:
   - `ProMdlToModelitem((ProMdl)solid, &model_item)`
   - `ProSelectionAlloc(NULL, &model_item, &featsel)`

## Correct Reusable Route

For default datum references:

- `FRONT -> PRO_DTMPLN_OFF_CSYS_X`
- `TOP -> PRO_DTMPLN_OFF_CSYS_Y`
- `RIGHT -> PRO_DTMPLN_OFF_CSYS_Z`

The csys selection must be:

- `PRT_CSYS_DEF`

This route is now packaged in code through:

- `CodexCreateCsysOffsetDatumPlane(...)`
- queue action `create_origin_datum_plane`

Example call:

```txt
action=create_origin_datum_plane;axis=FRONT;offset=6.000;
```

Equivalent generic call:

```txt
action=create_datum_plane;reference=FRONT;offset=6.000;
```

## Error Points To Avoid

Do not repeat these mistakes:

1. Do not freestyle the datum tree by flat-adding all elements in one pass.
   Official success required: main tree + separate constraint subtree + separate off-csys subtree.

2. Do not switch to unsupported csys shortcuts just because `FRONT/TOP/RIGHT` look simple.
   Keep the route mapped to `TestDtmPln`.

3. Do not use the wrong model selection owner for feature creation.
   For this validated origin-based route, the successful path used:
   `ProSelectionAlloc(NULL, &model_item, &featsel)` on the current solid model item.

4. Do not free `ProReference` immediately after `ProSelectionToReference(...)` when building the tree in the official utility style.
   In this path, early release can destabilize the stored reference and reintroduce crashes.

5. Do not mix the named planar-reference offset route and the default-csys offset route during debugging.
   Keep the failing unit isolated.

## Stable Debug Signals

Successful chain should show:

- `named_ref_axis_map=FRONT->1`
- `named_datum_plane_find_csys=0(NO_ERROR)`
- `csys_step_alloc_root=0(NO_ERROR)`
- `csys_step_set_feature_type=0(NO_ERROR)`
- `csys_step_add_constraints=0(NO_ERROR)`
- `csys_step_add_constraint=0(NO_ERROR)`
- `csys_step_set_constr_type=0(NO_ERROR)`
- `csys_step_set_constr_ref=0(NO_ERROR)`
- `csys_step_set_axis=0(NO_ERROR)`
- `csys_step_set_offset=0(NO_ERROR)`
- `csys_step_owner_model_sel=0(NO_ERROR)`
- `csys_step_prepare_create=0(NO_ERROR)`
- `csys_step_create=0(NO_ERROR)`

## Reuse Rule

When a future task asks for a new datum plane based on the origin/default frame:

1. Prefer `create_origin_datum_plane`.
2. Only use `FRONT/TOP/RIGHT` mapping to `X/Y/Z`.
3. Keep the implementation anchored to `TestDtmPln` and `UtilTree`.
4. If this route fails again, debug only inside the csys-offset builder, not in unrelated sketch or feature code.
