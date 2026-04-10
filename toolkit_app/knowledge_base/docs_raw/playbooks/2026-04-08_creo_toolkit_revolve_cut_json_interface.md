# Creo Toolkit Revolve Cut JSON Interface

Date: 2026-04-08

## Canonical Action

- `create_revolve_cut_json`

Queue form:

```text
action=create_revolve_cut_json;reference={place_plane};orient_reference={orient_plane};section_json_file={abs_path};angle={deg}
```

## Scope

- Internal-sketch revolve cut
- Named sketch plane
- Named orientation plane
- Internal sketch centerline used as revolve axis
- Explicit section geometry loaded from JSON

## Stable Section JSON Contract

Version:

```json
{
  "version": "revolve-section.v1",
  "units": "mm",
  "entities": [
    { "kind": "centerline", "x1": 0.0, "y1": 0.7, "x2": 0.0, "y2": 0.1 },
    { "kind": "line", "x1": 0.0, "y1": 0.5, "x2": 0.0, "y2": 0.7 },
    { "kind": "line", "x1": 0.0, "y1": 0.7, "x2": 1.5, "y2": 0.7 },
    { "kind": "arc", "center_x": 0.0, "center_y": -3.0, "radius": 3.5, "start_angle": 1.12, "end_angle": 1.57 }
  ]
}
```

Current stable entity kinds:

- `centerline`
- `line`
- `arc`

## Official Basis

- `UgSktRevolveThinCut.c`
- `ProRevolve.h`

## Failure-Avoidance Rules

- Do not package this path without a centerline in the section.
- Keep the revolve axis internal unless a separately validated external-axis route is required.
- Use named planes that already exist in the current model.
- Prefer explicit geometry from model-detail extraction over replaying projected references.
- Treat sweep/thread reconstruction as a separate capability; do not overload this interface for helical cuts.
