# Creo TOOLKIT Knowledge Base

This directory stores a local, offline learning system for Creo TOOLKIT.

## Structure

- `docs_raw/` - mirrored raw source files copied from the official PTC install tree and local extracted samples.
- `docs_parsed/` - normalized chunk files generated from raw documents.
- `index/` - searchable local index files.
- `playbooks/` - validated workflows and runbooks.
- `cases/` - debug logs and iteration notes from real runs.
- `capability_map.md` / `capability_map.json` - canonical natural-language-to-action-to-Bohr mapping.
- Active mainline: `ribs=3 staged sketch -> external sketch protrusion`
- Disabled crash path: `ribs=2`

## Entry Points

- `update_knowledge.ps1` - rebuild the knowledge base from local sources.
- `kb.js build` - scan, copy, parse, and index documents.
- `kb.js search <query>` - search the local index.
- `kb.js auto <query>` - search the local index and return official sources, validated playbooks, cases, and a recommended call chain.
- `kb.js case` - save a debug log as a case record.

## Recommended Workflow

1. Run the update command after adding or changing sample files.
2. Save each successful or failed experiment as a case.
3. Keep only validated patterns in playbooks.
4. Search by API name, sample name, or error code before changing code.
5. Use `auto` when you want the system to suggest the likely next official sample or API chain automatically.
6. Check `capability_map.md` before adding a new planner rule or queue action.
