## Source Layout

This directory holds split implementation modules that are included by
`codex_toolkit_bridge.c` to keep the refactor low-risk while making the
codebase easier to navigate.

- `codex_profiles.inc`
  - 2D B-rep profile data structures
  - `profile_json` parsing
  - section population/build helpers
  - stable sketch finalize pipeline

- `codex_feature_ops.inc`
  - datum plane creation
  - sketch-only feature creation
  - extrude / cut / hole / round feature operations
  - model analysis and feature-specific helpers
  - owns high-level feature entry points and delegates specialized sweep logic

- `codex_queue_ui.inc`
  - queue parsing
  - sequential packaged action dispatch
  - Creo menu commands
  - `user_initialize` / `user_terminate`

- `codex_open_path_sketch.inc`
  - open-path sketch population helpers
  - minimal dimensioning / autodim / regenerate strategies
  - runtime projection-context aware section finishing

- `codex_sweep_ops.inc`
  - stable aggregator include for all sweep-related code
  - keeps the bridge include path unchanged while delegating to `modules/sweep/`

- `sweep/codex_sweep_decls.inc`
  - sweep/helical function declarations
  - shared top-level comments and module contract

- `sweep/codex_sweep_helical_matrix.inc`
  - helical XML/matrix probes
  - helical first-create variant experiments

- `sweep/codex_sweep_helical_core.inc`
  - helical root builders
  - helical section shell builders
  - staged helical execution path

- `sweep/codex_sweep_curve_cut.inc`
  - legacy ordinary curve-driven sweep cut path
  - minimal sweep experiments and compatibility code

- `sweep/codex_sweep_profile_helpers.inc`
  - profile section probes
  - circle/triangle helpers
  - section write/solve debug helpers

- `sweep/codex_sweep_newtree_builders.inc`
  - guide-driven active sweep builders
  - root / frame / profile subtree construction
  - extract-time `PRO_E_SKETCHER` pointer decoding

- `sweep/codex_sweep_equation_sweep.inc`
  - equation-curve-based active sweep orchestrator
  - wires queue inputs into guide-compliant builders
  - owns first-create / extract / redefine execution flow

The top-level `codex_toolkit_bridge.c` now keeps shared includes,
constants, low-level element-tree helpers, logging, prompt helpers,
and common utilities used across modules.
