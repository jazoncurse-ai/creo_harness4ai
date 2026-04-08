# Official API Checklist

## Goal

Get `codex_toolkit_bridge.dll` loaded by Creo through `protk.dat`.

## Current status on this machine

- Creo runtime: present
- CreoJS runtime: present
- `protk_unlock.exe`: present
- Pro/TOOLKIT headers: missing
- MSVC compiler: missing from current shell
- Workspace DLL: not built yet

## Do this in order

1. Restore the original Creo installation media referenced by the installer:
   `C:\Users\诸卓成\Downloads\Creo10-100WIN-CD-470_10-0-5-0_Win64`
2. Install or repair the Creo optional component that provides:
   `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit\includes`
3. Run:
   `powershell -ExecutionPolicy Bypass -File C:\Users\诸卓成\Documents\Playground\toolkit_app\prepare_creo_api_toolkits.ps1`
4. Run:
   `powershell -ExecutionPolicy Bypass -File C:\Users\诸卓成\Documents\Playground\toolkit_app\launch_creo_reconfigure.ps1`
5. Run:
   `powershell -ExecutionPolicy Bypass -File C:\Users\诸卓成\Documents\Playground\toolkit_app\install_vs_buildtools.ps1`
6. Open a Developer Command Prompt, then run:
   `powershell -ExecutionPolicy Bypass -File C:\Users\诸卓成\Documents\Playground\toolkit_app\build_toolkit.ps1`
7. Confirm the DLL exists:
   `C:\Users\诸卓成\Documents\Playground\toolkit_app\x86e_win64\codex_toolkit_bridge.dll`
8. Add the generated line from:
   `C:\Users\诸卓成\Documents\Playground\toolkit_app\config.pro.snippet.txt`
   into your active `config.pro`, or load:
   `C:\Users\诸卓成\Documents\Playground\toolkit_app\protk.dat`
   from Creo Auxiliary Applications.
9. Start Creo and verify the load message appears.

## Verification

After environment changes, re-run:

```powershell
npm run creo:preflight
npm run creo:doctor
```

The key success signals are:

- Toolkit headers become `[ok]`
- `cl.exe` becomes `[ok]`
- Candidate DLL becomes `[ok]`
