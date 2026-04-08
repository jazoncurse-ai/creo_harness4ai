# 2026-04-07 tkuse_Creo10000 Userguide Anchor Rules

## Primary Source

- `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit\tkuse_Creo10000.pdf`

Use this PDF as the project-level userguide anchor for:

- sketch section handling
- external sketch protrusion / cut
- round element trees

Sample pages remain useful, but this userguide is the broader authority for
element-tree rules and dependency notes.

## Sketch and Section Rules

Validated anchor pages:

- page 1042: `ProSectionAutodim`
- page 1040/1041/1048: `ProSectionRegenerate`
- page 1056: `ProSectionEntityFromProjection`

Project rule derived from these pages:

1. choose sketch plane
2. choose orientation reference
3. project stable references when needed
4. add geometry entities
5. run `ProSectionAutodim`
6. run `ProSectionRegenerate`
7. write section back
8. redefine the sketch feature

## Extrude / Cut Dependency Rules

Validated anchor pages:

- page 1062 and nearby: `PRO_E_STD_DIRECTION`, `PRO_E_STD_MATRLSIDE`
- page 1051: `PRO_E_SEC_USE_SKETCH`

Project rule derived from these pages:

- `PRO_E_STD_DIRECTION` and `PRO_E_STD_MATRLSIDE` are dependent on a fully
  defined `PRO_E_STD_SECTION`
- do not treat cut direction and cut region as the same concept
- for packaged cuts, default cut region must remain the closed-sketch interior
  unless the caller explicitly overrides it

## Round Rules

Validated anchor pages:

- pages 951-956: round/chamfer element-tree details

Project rule derived from these pages:

- `PRO_E_FEATURE_TYPE` must be `PRO_FEAT_ROUND`
- `PRO_E_RNDCH_SETS` contains one or more `PRO_E_RNDCH_SET`
- `PRO_E_RNDCH_REFERENCE_TYPE = PRO_ROUND_REF_EDGE` requires
  `PRO_E_STD_CURVE_COLLECTION_APPL`
- `PRO_E_RNDCH_RADII -> PRO_E_RNDCH_RADIUS -> PRO_E_RNDCH_LEG1`
  carries the effective round radius
- `PRO_E_RNDCH_AUTO_CONTINUE` is relevant for edge-reference rounds
- `PRO_E_RNDCH_ATTACH_TYPE` controls whether the round consumes geometry

## Packaging Rule

When changing sketch / cut / round behavior:

1. check this userguide first
2. check the local sample implementation second
3. only then change the bridge code
