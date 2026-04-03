# Creo TOOLKIT Official Sample First Rule

Date: 2026-04-02

## Rule

All Creo TOOLKIT modeling code in this project must use official PTC API samples as the primary structural reference.

Do not invent a feature element tree, sketch placement flow, datum creation flow, or model creation sequence unless it can be mapped back to an official sample first.

All API usage rules must be checked against the local official reference directory first:
`D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit`

Official website content may be used only as an additional official clarification source after checking the local reference set.

Problem solving in this project must prioritize the highest-efficiency convergence path instead of repeated enumerate-and-guess debugging.

## Required Workflow

1. Identify the target operation.
2. Check the local official reference directory for the corresponding headers, docs, samples, and usage constraints.
3. Find the closest official PTC sample that demonstrates the same API structure.
4. Reuse that sample's element-tree pattern, call ordering, and validation sequence.
5. Only then adapt parameters, names, and logging for this project.

## Restrictions

- Do not freestyle the main execution path.
- Do not replace official structure with guessed shortcuts.
- Do not merge unvalidated ideas directly into the production branch of the Toolkit flow.
- Do not override a local official rule with personal inference.
- Do not keep expanding trial branches when a narrower, more decisive validation path is available.
- If no official sample supports the intended route yet, stop that route and keep the stable path.
- At sketch stage, do not commit profile geometry until the mandatory sketch stability rule has been satisfied.

## Stability Policy

When a new implementation conflicts with stability, prefer rollback to the last officially aligned and validated path.

When diagnosing failures, reduce the search space quickly, isolate the smallest decisive failing unit, and validate that unit first.

## Current Official Anchors

- Local primary reference root: `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit`
- `UgSktFirstFeatureCreate` for sketch-first protrusion flow.
- `SketchFeatureCreate.c` for section population, autodim, regenerate, and redefine flow.
- `UgDatumCreate.c` for datum plane feature-tree construction.
- `TestDtmPln.c` for default datum plane patterns and datum-related structure checks.

## Mandatory Sketch Stability Rule

All sketch creation in this project must execute this fixed sequence before the sketch can be treated as valid:

1. select sketch plane
2. select orientation reference plane
3. project stable references into the section
4. add profile geometry entities
5. run `Autodim`
6. run `Regenerate`
7. write section back to sketcher
8. redefine the sketch feature

This rule is mandatory for rectangle, circle, hexagon, slot, and future custom profiles.

Shape is allowed to vary. The sketch pipeline is not allowed to vary.

## Project Intent

The purpose of this rule is to make the system learn Creo modeling from the bottom-layer official API usage rather than from ad hoc experiments.
