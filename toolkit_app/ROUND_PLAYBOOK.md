# Round Playbook

## Purpose

Record the first verified round-feature path so the execution layer keeps using the working method.

## Verified baseline

- Date: `2026-03-22`
- First stable target: one small round on a simple block
- Test queue:
  - `action=create_part;name=demo_round_block`
  - `action=create_block;length=120;width=80;height=20`
  - `action=round_edge;radius=1`
  - `action=save_model;suggestedName=demo_round_block`

## Required success signals

Read `D:\PTC\CodexToolkitBridge\queue\last_run_debug.txt` and confirm:

- `mode=primary_round_edges`
- `round_collect_primary_edges=0(NO_ERROR)`
- `round_edge_count=1`
- `round_build_curve_collection=0(NO_ERROR)`
- `round_prepare_create=0(NO_ERROR)`
- `round_create_attempt=0(NO_ERROR)`
- `round_feature_created=1`

## Implementation rule

- Follow official round samples:
  - `UgEdgeRoundCreate`
  - `UgRoundTemplate`
  - `PTAEToRound`
- Keep the round tree minimal:
  - `PRO_E_FEATURE_TYPE = PRO_FEAT_ROUND`
  - `PRO_E_RNDCH_SETS`
  - `PRO_E_RNDCH_SET`
  - `PRO_E_RNDCH_REFERENCES`
  - `PRO_E_STD_CURVE_COLLECTION_APPL`
  - `PRO_E_RNDCH_RADII`
  - `PRO_E_RNDCH_LEG1`
- Start with exactly one edge.
- Clamp radius small first. Current stable proof radius: `1.0`.

## Edge-selection rule that worked

- Do not require an orthogonal edge pair for the first round proof.
- If largest-plane logic is not reliable enough, fall back to global planar-edge scanning across the solid.
- From the global edge pool, select the longest straight edge and use that single edge as the round reference.

Debug markers for this path:

- `stage=round_global_edge_pool; count=...`
- `stage=round_longest_edge_selected; index=...; length=...`
- `stage=round_use_global_longest_edge_fallback`

## Mistakes to avoid

- Do not block first-round creation on "orthogonal edge pair found".
- Do not start by rounding many edges on a complex model.
- Do not use a large radius before checking local thickness/height clearance.
- Do not roll back to earlier crashing reference-chain variants after `round_feature_created=1` is confirmed.
