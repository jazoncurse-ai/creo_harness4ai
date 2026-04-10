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

- `codex_queue_ui.inc`
  - queue parsing
  - sequential packaged action dispatch
  - Creo menu commands
  - `user_initialize` / `user_terminate`

The top-level `codex_toolkit_bridge.c` now keeps shared includes,
constants, low-level element-tree helpers, logging, prompt helpers,
and common utilities used across modules.
