# Codex Toolkit Bridge

Minimal official Creo Pro/TOOLKIT DLL scaffold for this workspace.

## What is ready

- Source entry points: `src/codex_toolkit_bridge.c`
- Build script: `build_toolkit.ps1`
- Registration file: `protk.dat`
- Message files: `text/usascii/codex_msgs.txt`, `text/chinese_cn/codex_msgs.txt`
- Diagnostics: `..\creo_toolkit_doctor.js`

## Build

```powershell
powershell -ExecutionPolicy Bypass -File .\toolkit_app\build_toolkit.ps1
```

This now:

1. Builds `toolkit_app/x86e_win64/codex_toolkit_bridge.dll`
2. Publishes an ASCII-only deployment to `D:\PTC\CodexToolkitBridge`
3. Writes deployed registration file to `D:\PTC\CodexToolkitBridge\protk.dat`

## Load In Creo

Use either:

- `Tools -> Auxiliary Applications -> Register` and select `D:\PTC\CodexToolkitBridge\protk.dat`
- Add the line from `config.pro.snippet.txt` into `config.pro`

## Notes

- The deploy path is intentionally ASCII-only because older Toolkit registration paths can be fragile with non-ASCII usernames.
- Current diagnostics may still report shell-level license warnings; the Toolkit DLL build itself is complete.

## Local Knowledge Base

This workspace now also includes a local, offline Creo TOOLKIT knowledge system:

- Root: `toolkit_app/knowledge_base`
- Update command: `powershell -ExecutionPolicy Bypass -File .\toolkit_app\update_knowledge.ps1`
- Search command: `powershell -ExecutionPolicy Bypass -File .\toolkit_app\update_knowledge.ps1 -Query "ProFeatureWithoptionsCreate"`
- Auto advisor: `powershell -ExecutionPolicy Bypass -File .\toolkit_app\update_knowledge.ps1 -Auto -Query "如何创建草绘拉伸"`

The knowledge base mirrors official PTC sample files, parses them into searchable chunks, and keeps validated workflows in `playbooks/` with real debug sessions in `cases/`.

## References

- Core of a Creo Toolkit Application
  https://support.ptc.com/help/creo_toolkit/protoolkit_plus/usascii/creo_toolkit/user_guide/Core_of_a_Creo_Toolkit_Application.html
- Registry Files
  https://support.ptc.com/help/creo_toolkit/protoolkit_pma/r12/usascii/creo_toolkit/user_guide/Registry_Files.html
- Linking Creo TOOLKIT Applications
  https://support.ptc.com/help/creo_toolkit/protoolkit_plus/usascii/creo_toolkit/user_guide/Linking_Creo_Toolkit_Applications.html
