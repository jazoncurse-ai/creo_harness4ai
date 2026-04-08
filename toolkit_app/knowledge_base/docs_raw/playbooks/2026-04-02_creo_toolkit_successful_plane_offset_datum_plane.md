# Creo TOOLKIT Successful Plane Offset Datum Plane

Date: 2026-04-02

## Intent

Create a new datum plane by referencing an existing planar surface or datum plane and offsetting along that reference plane's normal direction.

This route does not require an extra offset-direction choice.

## Official Basis

Primary local references:

- `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit\protkdoc\samples\UgDatumCreate_c.html`
- `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit\protkdoc\samples\TestDtmPln_c.html`
- `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit\includes\ProDtmPln.h`

Required structure:

1. Reference object must be a planar surface or planar datum plane surface.
2. Constraint type must be `PRO_DTMPLN_OFFS`.
3. The tree under that constraint must contain:
   - `PRO_E_DTMPLN_CONSTR_REF`
   - `PRO_E_DTMPLN_CONSTR_REF_OFFSET`
4. The offset direction is implicit from the plane normal. No separate `X/Y/Z` axis choice is needed.

## Packaged Interface

Preferred reusable call:

```txt
action=create_plane_offset_datum_plane;reference=FRONT;offset=6.000;
```

Compatible generic call:

```txt
action=create_datum_plane;reference=FRONT;offset=6.000;
```

Current packaged meaning of `create_datum_plane` default mode:

- `mode=plane`

Explicit mode form:

```txt
action=create_datum_plane;mode=plane;reference=FRONT;offset=6.000;
```

## When To Use

Use this route when the new plane should be created from:

- `FRONT`
- `TOP`
- `RIGHT`
- a user-created datum plane
- a planar model face

as a plane-normal offset.

## When Not To Use

Do not use this route when the request is actually based on the default coordinate system orientation.

For default origin/csys-based construction, use:

```txt
action=create_origin_datum_plane;axis=FRONT;offset=6.000;
```

## Error Points To Avoid

1. Do not ask for a separate offset direction when the reference is already a plane.
   Plane offset direction is the plane normal.

2. Do not mix this route with csys-offset logic.
   `plane-normal offset` and `origin-csys offset` must stay as two separate execution paths.

3. Do not skip planar validation.
   A non-planar face must not enter this route.

4. Do not improvise the feature tree.
   Keep the route aligned to `UgDatumCreate` and `TestDtmPln`.

## Reuse Rule

For future tasks:

1. If the user says "based on a plane" or "from this plane offset", choose `create_plane_offset_datum_plane`.
2. If the user says "based on the origin/default frame", choose `create_origin_datum_plane`.
3. Keep these two interfaces separated in analysis and execution.
