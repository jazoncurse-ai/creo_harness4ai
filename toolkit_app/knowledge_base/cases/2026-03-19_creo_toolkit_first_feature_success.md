# Case: First Feature Success

- Date: 2026-03-19
- Goal: make Creo execute one stable Toolkit task.
- Environment: Creo 10.0.5.0, official local samples, company template part.
- Outcome: success.

## Notes

The working path matched the official sample pattern:

- create an incomplete feature
- extract `PRO_E_SKETCHER`
- allocate a fresh `ProSection2DAlloc`
- set the section back
- redefine the feature

## Why It Matters

This case is the baseline for future iterations. If a later change crashes Creo or returns `BAD_INPUTS`, compare it against this case first.
