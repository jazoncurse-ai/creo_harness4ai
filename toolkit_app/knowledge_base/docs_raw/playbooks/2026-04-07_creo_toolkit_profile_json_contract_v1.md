# Creo TOOLKIT Profile JSON Contract v1

## Purpose

This is the preferred LLM-to-bridge format for custom 2D sketch profiles.

The LLM should output bounded topology data.
The bridge should own Creo API execution.

## Contract name

- `version = "brep-2d.v1"`

## Required top-level fields

```json
{
  "version": "brep-2d.v1",
  "units": "mm",
  "vertices": [],
  "edges": [],
  "loops": [],
  "profile": {}
}
```

## Field rules

### `units`

Current required value:

- `"mm"`

### `vertices`

Each vertex:

```json
{ "id": "v1", "x": 0.0, "y": 0.0 }
```

Rules:

- `id` must be unique
- coordinates are sketch-local 2D coordinates

### `edges`

Current stable edge kind:

- `"line"`

Line edge format:

```json
{ "id": "e1", "kind": "line", "start": "v1", "end": "v2" }
```

Rules:

- `id` must be unique
- `start` and `end` must reference existing vertex ids
- edge direction is allowed to be explicit; the loop controls traversal order

Reserved future kinds:

- `"arc"`
- `"circle"`
- `"spline"`

### `loops`

Loop format:

```json
{ "id": "outer", "edge_ids": ["e1", "e2", "e3", "e4"] }
```

Rules:

- `id` must be unique
- `edge_ids` order must form a closed loop
- current baseline expects one outer loop

### `profile`

Profile format:

```json
{
  "outer_loop": "outer",
  "inner_loops": []
}
```

Rules:

- `outer_loop` must reference a loop id
- `inner_loops` is reserved for future cutouts/holes

## Current bridge baseline

Current implementation baseline supports:

- one outer loop
- line edges only
- no inner loops yet

This is enough for:

- rectangle
- polygon
- L-shape
- many polyline-based custom profiles

## Minimum valid example: rectangle

```json
{
  "version": "brep-2d.v1",
  "units": "mm",
  "vertices": [
    { "id": "v1", "x": -40.0, "y": -25.0 },
    { "id": "v2", "x": 40.0, "y": -25.0 },
    { "id": "v3", "x": 40.0, "y": 25.0 },
    { "id": "v4", "x": -40.0, "y": 25.0 }
  ],
  "edges": [
    { "id": "e1", "kind": "line", "start": "v1", "end": "v2" },
    { "id": "e2", "kind": "line", "start": "v2", "end": "v3" },
    { "id": "e3", "kind": "line", "start": "v3", "end": "v4" },
    { "id": "e4", "kind": "line", "start": "v4", "end": "v1" }
  ],
  "loops": [
    { "id": "outer", "edge_ids": ["e1", "e2", "e3", "e4"] }
  ],
  "profile": {
    "outer_loop": "outer",
    "inner_loops": []
  }
}
```

## Minimum valid example: hexagon

```json
{
  "version": "brep-2d.v1",
  "units": "mm",
  "vertices": [
    { "id": "v1", "x": 30.0, "y": 0.0 },
    { "id": "v2", "x": 15.0, "y": 25.98 },
    { "id": "v3", "x": -15.0, "y": 25.98 },
    { "id": "v4", "x": -30.0, "y": 0.0 },
    { "id": "v5", "x": -15.0, "y": -25.98 },
    { "id": "v6", "x": 15.0, "y": -25.98 }
  ],
  "edges": [
    { "id": "e1", "kind": "line", "start": "v1", "end": "v2" },
    { "id": "e2", "kind": "line", "start": "v2", "end": "v3" },
    { "id": "e3", "kind": "line", "start": "v3", "end": "v4" },
    { "id": "e4", "kind": "line", "start": "v4", "end": "v5" },
    { "id": "e5", "kind": "line", "start": "v5", "end": "v6" },
    { "id": "e6", "kind": "line", "start": "v6", "end": "v1" }
  ],
  "loops": [
    { "id": "outer", "edge_ids": ["e1", "e2", "e3", "e4", "e5", "e6"] }
  ],
  "profile": {
    "outer_loop": "outer",
    "inner_loops": []
  }
}
```

## LLM generation rules

The LLM should:

1. output only bounded topology
2. avoid Creo API names in the profile payload
3. keep ids stable and unique
4. ensure loop order closes geometrically
5. avoid self-intersection

The LLM should not:

- output `Autodim`, `Regenerate`, or `Redefine`
- output feature-tree elements
- output Creo selection handles
