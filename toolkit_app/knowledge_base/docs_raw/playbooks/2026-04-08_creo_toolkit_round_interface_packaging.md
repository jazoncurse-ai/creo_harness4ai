# 2026-04-08 Creo TOOLKIT Round Interface Packaging

## Purpose

Package the validated round feature path as reusable queue actions and MCP/HTTP-callable tools, the same way datum-plane and sketch-extrude capabilities were packaged earlier.

## Official Basis

- `tkuse_Creo10000.pdf`
- `UgEdgeRoundCreate.c`
- `UgRoundTemplate.c`
- `ProRound.h`

## Packaged Interfaces

### Queue actions

- `action=create_primary_round;radius={R};`
- `action=create_secondary_round;radius={R};`

Compatibility aliases remain:

- `action=round_edge;radius={R};`
- `action=round_edge_secondary;radius={R};`

### MCP / HTTP tools

- `create_primary_round`
- `create_secondary_round`

## Packaged Rule

- round remains a Creo-side feature operation; MCP/HTTP only queue the canonical action
- the Creo execution path uses a constant-radius round tree
- seed edges are collected first, then tangent-chain continuation is added
- round radius must use the requested value directly
- attach type remains `PRO_ROUND_ATTACHED`
- do not depend on `AUTO_CONTINUE` as a primary strategy

## Why This Packaging Matters

- users and agents can call round with the same interface discipline as datum planes and sketch extrudes
- queue actions, MCP tools, and playbooks stay aligned
- future round refinements can improve edge-selection heuristics without changing the external interface
