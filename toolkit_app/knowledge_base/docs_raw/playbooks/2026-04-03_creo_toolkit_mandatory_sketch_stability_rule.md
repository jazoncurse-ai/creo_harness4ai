# 2026-04-03 Creo TOOLKIT Mandatory Sketch Stability Rule

## Rule

All sketch-stage work in this project must execute the same fixed stability pipeline before the sketch is considered valid.

## Mandatory Sequence

1. select sketch plane
2. select orientation reference plane
3. project stable references into the section
4. add profile geometry entities
5. run `Autodim`
6. run `Regenerate`
7. write the section back into the sketcher element
8. redefine the sketch feature

## Scope

This rule applies to:

- rectangle sketches
- circle sketches
- hexagon sketches
- slot sketches
- future custom profile sketches

## Design Principle

- shape content can be free
- sketch pipeline cannot be free

Future shape builders are only allowed to replace step 4.
They must not bypass the fixed sketch pipeline.

## Purpose

This rule exists to prevent empty sketches and unstable section submission when new profile types are added.
