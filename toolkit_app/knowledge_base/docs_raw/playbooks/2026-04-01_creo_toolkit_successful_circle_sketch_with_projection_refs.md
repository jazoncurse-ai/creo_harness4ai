# Creo TOOLKIT Successful Circle Sketch With Projection Refs

This playbook records the verified workflow that successfully produced a circle sketch for a cylinder feature in Creo.

## Verified Flow

1. Create an incomplete sketched curve feature with official `PRO_E_STD_SECTION` and `PRO_E_STD_SEC_SETUP_PLANE` placement.
2. Use a placement plane plus an orientation reference plane.
3. Get the current sketch section from `PRO_E_SKETCHER`.
4. Before adding the circle, project two reference planes into the section.
5. Add the circle entity to the current section.
6. Run `ProSectionAutodim` and `ProSectionRegenerate`.
7. Write the section back with `ProElementSpecialvalueSet`.
8. Redefine the sketch feature.
9. Use the completed sketch as the external sketch for protrusion.

## What Made This Stable

- A standalone circle was not stable enough for `Autodim`.
- The real fix was adding projection references before the circle so the center had positional context.
- The sketch must be written back to `PRO_E_SKETCHER` before redefine.
- This path is confirmed by Creo logs:
  `circle_entity_add=0`, `circle_autodim=0` after projection refs were added.

## Guardrails

- Do not treat a circle as a free-floating sketch entity.
- For circular first features, add projected references first.
- Keep the flow official:
  `Get section -> add refs/entities -> autodim -> regenerate -> set back -> redefine`.

## Reference Files

- [codex_toolkit_bridge.c](/C:/Users/诸卓成/Documents/Playground/toolkit_app/src/codex_toolkit_bridge.c)
- [SketchFeatureCreate.c](/C:/Users/诸卓成/Documents/Playground/toolkit_app/media_extract/official_samples_docs_all/protoolkit/protk_appls/pt_examples/pt_feature/SketchFeatureCreate.c)
- [UgSktFirstFeatureCreate.c](/C:/Users/诸卓成/Documents/Playground/toolkit_app/media_extract/official_extrude_examples/protoolkit/protk_appls/pt_userguide/ptu_featcreat/UgSktFirstFeatureCreate.c)
