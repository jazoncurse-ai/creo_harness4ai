# Screw Stage Template

Date: 2026-04-14

Purpose:
- freeze the current `pending_actions.txt` as a reusable staged screw rebuild template
- keep the queue contract explicit while the screw workflow is still being refined

Template file:
- `D:\PTC\CodexToolkitBridge\queue\model-ref\pending_actions_screw_stage_template.txt`

Current sequence:
1. base shaft extrude
2. head extrude
3. primary round
4. chamfer
5. revolve cut
6. secondary round
7. tertiary round
8. equation curve
9. equation-curve-driven sweep cut
10. save model

Current sweep route:
- `create_equation_curve_sweep;operation=cut`
- this is the latest canonical sweep interface and replaces the older helical-cut command for this screw template

Current revolve assumptions:
- sketch plane: `RIGHT`
- orientation reference: `TOP`
- section json: `D:\PTC\CodexToolkitBridge\queue\rebuild_current_revolve_section.json`

Usage rule:
- treat this as a stage template, not a final golden rebuild
- copy from this template when iterating screw geometry rather than rewriting the queue from scratch
