# Creo TOOLKIT 2D B-rep Profile Builder Rule

## Goal

Do not treat each sketch shape as a one-off procedural branch.
Treat each sketch shape as a reusable 2D topology object that can be produced by an LLM and then converted into Creo section geometry.

## Mandatory topology abstraction

Every profile should be represented as:

1. `vertices`
2. `edges`
3. `loops`
4. `profile`

Current stable edge kind:

- `line`

Future edge kinds can extend the same model:

- `arc`
- `circle`
- `spline`

## Mandatory execution split

1. LLM/planner decides profile topology
2. profile builder emits 2D B-rep data
3. bridge converts 2D B-rep into Creo section entities
4. fixed sketch pipeline executes:
   - sketch plane
   - orientation reference plane
   - projection references
   - section entity add
   - `Autodim`
   - `Regenerate`
   - write-back
   - `Redefine`

## What must not happen

- no shape-specific `Autodim`/`Regenerate` pipelines
- no direct LLM emission of raw Creo section API sequences
- no bypass of the fixed sketch stability rule

## Why this is the right LLM hook

An LLM is better at generating compact topology and intent than low-level Creo API call order.
The bridge should own Creo-specific execution.

## Current baseline

Rectangle, hexagon, and L-shape profile builders now use the shared 2D B-rep topology path in:

- `codex_toolkit_bridge.c`
