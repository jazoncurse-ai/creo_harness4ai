# Playbooks

Validated workflows live here.

Only keep procedures that have been run successfully in Creo and confirmed with logs.

## Current Validated Items

- `2026-03-19_creo_toolkit_successful_first_feature.md`
- `2026-04-01_creo_toolkit_successful_circle_sketch_with_projection_refs.md`
- `2026-04-02_creo_toolkit_official_sample_first_rule.md`
- `2026-04-02_creo_toolkit_successful_origin_datum_plane_offset.md`
- `2026-04-02_creo_toolkit_successful_plane_offset_datum_plane.md`
- `2026-04-03_creo_toolkit_successful_plane_sketch_extrude_interface.md`
- `2026-04-03_creo_toolkit_current_interface_catalog.md`
- `2026-04-03_creo_toolkit_successful_plane_rectangle_sketch_interface.md`
- `2026-04-03_creo_toolkit_mandatory_sketch_stability_rule.md`
- `2026-04-07_creo_toolkit_plane_sketch_extrude_cut_interface.md`
- `2026-04-07_creo_toolkit_plane_sketch_extrude_cut_json_interface.md`
- `2026-04-07_creo_toolkit_projection_follows_active_sketch_plane_rule.md`
- `2026-04-07_creo_toolkit_cut_region_interior_rule.md`
- `2026-04-07_tkuse_creo10000_userguide_anchor_rules.md`
- `2026-04-08_creo_toolkit_round_interface_packaging.md`
- `2026-04-08_creo_toolkit_revolve_cut_json_interface.md`
- `2026-04-09_creo_toolkit_open_path_sketch_interface.md`
- `2026-04-10_creo_toolkit_section_sketch_research_summary.md`
- `2026-04-11_creo_toolkit_equation_curve_creation_debug_summary.md`
- `2026-04-11_creo_toolkit_equation_curve_interface.md`
- `2026-04-11_creo_toolkit_queue_action_manual.md`
- `2026-04-14_creo_toolkit_equation_curve_sweep_interface.md`
- `2026-04-14_screw_stage_template.md`

## Project Rules

- Creo TOOLKIT code changes must not depart from official PTC API samples.
- Official usage rules must be verified against the local Creo TOOLKIT reference directory first: `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit`.
- The local official reference directory is the primary authority for API usage in this project; official PTC website content is a secondary supplement when local materials need clarification.
- Problem solving must prioritize the highest-efficiency convergence path; avoid low-efficiency enumerate-and-guess debugging.
- Before implementing or modifying a Creo feature path, first map it to an official sample structure.
- If no matching official sample structure is identified, do not improvise the element tree or creation flow in the main execution path.
- Prefer stable rollback over speculative implementation when a path is not yet aligned to an official sample.
- Any queue-action packaging or refresh must update the queue-action manual, capability map, and playbook index in the same change.
- All sketch-stage work must follow the mandatory sketch stability rule before any profile geometry is committed.
- For both packaged protrusion and packaged cut interfaces, projection references must be chosen relative to the active sketch plane and its orientation reference; never hard-code a global fallback plane without checking whether it is valid for the current sketch plane.
- For packaged cut interfaces, `direction` and `material_side` are separate controls. Default cut direction may vary by face/reference, but default cut region must remain the interior of the closed sketch unless an explicit override is requested.
- `tkuse_Creo10000.pdf` is the project-level userguide anchor for sketch, extrude/cut dependency rules, and round element-tree rules; sample pages should be used as implementation examples under that umbrella.
