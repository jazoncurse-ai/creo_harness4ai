# Claude Code Handoff

## Workspace

- Root: `C:\Users\诸卓成\Documents\Playground`
- Current branch: `codex/plane-extrude-interfaces`
- Repo state: working tree is dirty; do not discard unrelated local changes
- Main stack: Node.js scripts + Creo TOOLKIT bridge + MCP wrapper

## What This Project Does

This workspace is mainly for driving Creo workflows through a local bridge layer.

The rough architecture is:

1. natural-language or MCP input
2. canonical queue action generation
3. Creo-side TOOLKIT execution

Important idea: the MCP/HTTP layer is only a tool surface. The actual execution authority stays in the Creo TOOLKIT bridge and queued actions.

## Current Focus

The most active area appears to be packaging and exposing validated Creo interfaces, especially around:

- datum planes
- sketch-first extrude
- extrude cut from JSON profile
- round interfaces
- revolve cut JSON interface

The current branch name suggests ongoing work around plane / sketch / extrude interfaces.

## Important Files To Read First

- `C:\Users\诸卓成\Documents\Playground\README.md`
- `C:\Users\诸卓成\Documents\Playground\package.json`
- `C:\Users\诸卓成\Documents\Playground\toolkit_app\mcp\README.md`
- `C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base\capability_map.md`
- `C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base\playbooks\README.md`
- `C:\Users\诸卓成\Documents\Playground\toolkit_app\mcp\tool-registry.js`
- `C:\Users\诸卓成\Documents\Playground\toolkit_app\src\codex_toolkit_bridge.c`

If continuing capability packaging work, also inspect:

- `C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base\docs_raw\playbooks\2026-04-08_creo_toolkit_round_interface_packaging.md`
- `C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base\docs_raw\playbooks\2026-04-08_creo_toolkit_revolve_cut_json_interface.md`

## Current Uncommitted Changes

Modified:

- `C:\Users\诸卓成\Documents\Playground\package.json`
- `C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base\capability_map.json`
- `C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base\capability_map.md`
- `C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base\playbooks\README.md`
- `C:\Users\诸卓成\Documents\Playground\toolkit_app\mcp\README.md`
- `C:\Users\诸卓成\Documents\Playground\toolkit_app\mcp\tool-registry.js`
- `C:\Users\诸卓成\Documents\Playground\toolkit_app\src\codex_toolkit_bridge.c`
- `C:\Users\诸卓成\Documents\Playground\toolkit_app\x86e_win64\codex_toolkit_bridge.dll`
- `C:\Users\诸卓成\Documents\Playground\toolkit_app\x86e_win64\codex_toolkit_bridge.obj`

Untracked:

- `C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base\docs_raw\playbooks\2026-04-08_creo_toolkit_revolve_cut_json_interface.md`
- `C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base\docs_raw\playbooks\2026-04-08_creo_toolkit_round_interface_packaging.md`
- `C:\Users\诸卓成\Documents\Playground\toolkit_app\rebuild_from_detail.js`
- `C:\Users\诸卓成\Documents\Playground\toolkit_app\src\modules\`

Assume these are intentional in-progress changes unless proven otherwise.

## Guardrails

- Use Chinese when replying to the user unless they ask otherwise.
- Read code first, then modify.
- Do not revert unrelated local changes.
- Prefer small, targeted edits.
- After changes, run the most relevant validation available.
- Be concise in explanations.

## Project Rules And Constraints

- Creo TOOLKIT implementation should stay aligned with official PTC sample structure.
- Before changing a Creo feature path, map it to an official sample first.
- Do not improvise the main execution path if there is no matching official basis.
- The local PTC reference directory is the primary authority:
  `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit`
- Sketch-stage work must follow the project's sketch stability rule.
- For cut interfaces, `direction` and `material_side` are separate controls.
- Default cut region should remain the interior of the closed sketch unless explicitly overridden.

## Useful Commands

From repo root:

```powershell
npm run creo:copilot
npm run creo:hotreload
npm run creo:bridge
npm run creo:mcp
npm run creo:http
npm run creo:doctor
npm run creo:kb:update
npm run creo:rebuild-detail
```

Note:

- `npm test` is not useful right now; it is a placeholder that exits with error.

## MCP / Queue Notes

- MCP tools are documented in `toolkit_app\mcp\README.md`
- Canonical queue writes go to:
  `D:\PTC\CodexToolkitBridge\queue\pending_actions.txt`
- Creo-side execution is triggered inside Creo via:
  `Codex -> Execute Pending Job`

## Suggested First Prompt For Claude Code

Use this as the first message:

```txt
请先阅读 TRANSFER.md、README.md、toolkit_app/mcp/README.md、toolkit_app/knowledge_base/capability_map.md，再继续当前工作。
要求：
- 用中文交流
- 先理解再修改
- 不要改无关文件
- 不要丢弃现有未提交改动
- 修改后执行最相关的验证
- 输出简洁，说明改了什么、为什么改
```

## If You Need To Continue The Current Work

Suggested order:

1. inspect git diff to understand the exact in-progress capability packaging work
2. confirm whether the branch is focused on plane/extrude interfaces only, or already includes round / revolve-cut packaging
3. continue from `toolkit_app/mcp/tool-registry.js` and `toolkit_app/src/codex_toolkit_bridge.c`
4. verify docs, capability map, and registry stay in sync
5. if binaries changed, avoid overwriting them blindly without understanding the source change

## Known Unknowns

- The exact user-facing task that was active immediately before this handoff is not pinned in code yet.
- There is no reliable automated test suite visible from `package.json`.
- Some generated / compiled artifacts are already modified locally.

When uncertain, prefer preserving the current local state and asking before any destructive cleanup.
