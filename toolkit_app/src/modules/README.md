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
  - sweep / helical-cut execution adapters
  - isolated feature-tree builders for trajectory-driven sweep features
  - single place to swap ordinary sweep vs staged 3D sweep implementations

The top-level `codex_toolkit_bridge.c` now keeps shared includes,
constants, low-level element-tree helpers, logging, prompt helpers,
and common utilities used across modules.
