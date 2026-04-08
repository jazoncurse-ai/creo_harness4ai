# cli-anything-creo

`cli-anything-creo` is a practical harness around a local Creo Pro/TOOLKIT workspace.

It wraps the real local assets already present on this machine:

- Creo installation under `D:\PTC\Creo10M050\Creo 10.0.5.0`
- local Toolkit workspace under `C:\Users\诸卓成\Documents\Playground\toolkit_app`
- offline official knowledge base mirrored in `knowledge_base`
- existing doctor, preflight, knowledge search, and build scripts

## Main commands

```powershell
cli-anything-creo workspace status
cli-anything-creo env doctor
cli-anything-creo env preflight
cli-anything-creo env build
cli-anything-creo kb search ProFeatureWithoptionsCreate
cli-anything-creo sample find TestExtrude
cli-anything-creo plane queue --kind place
cli-anything-creo plane show-queue
cli-anything-creo registry show
cli-anything-creo guide next
```

Running `cli-anything-creo` with no subcommand starts the REPL.

## Datum plane validation flow

To queue the existing Toolkit datum-plane validation path:

```powershell
python -m cli_anything.creo plane queue --kind place
python -m cli_anything.creo plane queue --reference FRONT --offset 5
python -m cli_anything.creo plane show-queue
```

This writes `pending_actions.txt` in:

- `D:\PTC\CodexToolkitBridge\queue`

Then load the Toolkit app in Creo and trigger the pending job execution path from the Codex Toolkit UI.

The new `--reference/--offset` path maps to a real queued action:

- `action=create_datum_plane;reference=FRONT;offset=5.000;`

For stability, `--reference` is currently limited to the built-in datum planes:

- `FRONT`
- `TOP`
- `RIGHT`
