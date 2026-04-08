from __future__ import annotations

import glob
import json
import os
import shutil
import subprocess
from pathlib import Path
from typing import Any


DEFAULT_WORKSPACE = r"C:\Users\诸卓成\Documents\Playground\toolkit_app"
DEFAULT_PLAYGROUND = r"C:\Users\诸卓成\Documents\Playground"
DEFAULT_CREO_BASE = r"D:\PTC\Creo10M050\Creo 10.0.5.0"
DEFAULT_SYSTEM_REG = r"D:\PTC\Protk.dat"
DEFAULT_QUEUE_DIR = r"D:\PTC\CodexToolkitBridge\queue"
DEFAULT_ACTIONS_FILE = os.path.join(DEFAULT_QUEUE_DIR, "pending_actions.txt")
DEFAULT_CONTEXT_FILE = os.path.join(DEFAULT_QUEUE_DIR, "pending_context.json")
SAFE_DATUM_REFERENCES = {"FRONT", "TOP", "RIGHT"}


def _read_text(path: str) -> str:
    with open(path, "r", encoding="utf-8", errors="replace") as f:
        return f.read()


def _read_json(path: str) -> Any:
    with open(path, "r", encoding="utf-8", errors="replace") as f:
        return json.load(f)


def _run(command: list[str], cwd: str) -> dict[str, Any]:
    executable = shutil.which(command[0]) or shutil.which(f"{command[0]}.cmd") or command[0]
    resolved = [executable] + command[1:]
    completed = subprocess.run(
        resolved,
        cwd=cwd,
        stdin=subprocess.DEVNULL,
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        close_fds=False,
        check=False,
    )
    return {
        "command": resolved,
        "cwd": cwd,
        "returncode": completed.returncode,
        "stdout": completed.stdout.strip(),
        "stderr": completed.stderr.strip(),
        "ok": completed.returncode == 0,
    }


def workspace_status(workspace_root: str = DEFAULT_WORKSPACE) -> dict[str, Any]:
    workspace_root = os.path.abspath(workspace_root)
    return {
        "workspace_root": workspace_root,
        "exists": os.path.isdir(workspace_root),
        "creo_base": DEFAULT_CREO_BASE,
        "creo_exists": os.path.isdir(DEFAULT_CREO_BASE),
        "knowledge_base_exists": os.path.isdir(os.path.join(workspace_root, "knowledge_base")),
        "bridge_source_exists": os.path.isfile(os.path.join(workspace_root, "src", "codex_toolkit_bridge.c")),
        "build_script_exists": os.path.isfile(os.path.join(workspace_root, "build_toolkit.ps1")),
        "doctor_report_exists": os.path.isfile(os.path.join(workspace_root, "doctor-report.json")),
        "registration_exists": os.path.isfile(os.path.join(workspace_root, "protk.dat")),
    }


def run_doctor(workspace_root: str = DEFAULT_WORKSPACE) -> dict[str, Any]:
    result = _run(["npm", "run", "creo:doctor"], cwd=os.path.dirname(workspace_root))
    report_path = os.path.join(workspace_root, "doctor-report.json")
    if os.path.isfile(report_path):
        result["report"] = _read_json(report_path)
    return result


def run_preflight(workspace_root: str = DEFAULT_WORKSPACE) -> dict[str, Any]:
    result = _run(["npm", "run", "creo:preflight"], cwd=os.path.dirname(workspace_root))
    snippet = os.path.join(workspace_root, "config.pro.snippet.txt")
    result["config_snippet_exists"] = os.path.isfile(snippet)
    if os.path.isfile(snippet):
        result["config_snippet"] = _read_text(snippet).strip()
    return result


def build_toolkit(workspace_root: str = DEFAULT_WORKSPACE) -> dict[str, Any]:
    result = _run(
        ["powershell", "-ExecutionPolicy", "Bypass", "-File", os.path.join(workspace_root, "build_toolkit.ps1")],
        cwd=os.path.dirname(workspace_root),
    )
    result["deploy_candidates"] = sorted(
        glob.glob(r"D:\PTC\CodexToolkitBridge\x86e_win64\codex_toolkit_bridge*.dll")
    )[-5:]
    return result


def kb_search(query: str, workspace_root: str = DEFAULT_WORKSPACE) -> dict[str, Any]:
    return _run(["npm", "run", "creo:kb:search", "--", query], cwd=os.path.dirname(workspace_root))


def parse_registration_file(path: str) -> dict[str, Any]:
    info: dict[str, Any] = {"path": path, "exists": os.path.isfile(path)}
    if not info["exists"]:
        return info
    entries: dict[str, str] = {}
    for raw_line in _read_text(path).splitlines():
        line = raw_line.strip()
        if not line or line.startswith("!"):
            continue
        if " " not in line:
            continue
        key, value = line.split(None, 1)
        entries[key.upper()] = value.strip()
    info["entries"] = entries
    info["name"] = entries.get("NAME")
    info["exec_file"] = entries.get("EXEC_FILE")
    info["text_dir"] = entries.get("TEXT_DIR")
    info["exec_exists"] = os.path.isfile(entries["EXEC_FILE"]) if entries.get("EXEC_FILE") else False
    info["text_dir_exists"] = os.path.isdir(entries["TEXT_DIR"]) if entries.get("TEXT_DIR") else False
    return info


def registration_status(workspace_root: str = DEFAULT_WORKSPACE) -> dict[str, Any]:
    return {
        "workspace": parse_registration_file(os.path.join(workspace_root, "protk.dat")),
        "system": parse_registration_file(DEFAULT_SYSTEM_REG),
    }


def find_samples(query: str, limit: int = 10) -> dict[str, Any]:
    roots = [
        Path(DEFAULT_CREO_BASE) / "Common Files" / "protoolkit" / "protk_appls",
        Path(DEFAULT_CREO_BASE) / "Common Files" / "protoolkit" / "protkdoc" / "samples",
        Path(DEFAULT_WORKSPACE) / "knowledge_base" / "playbooks",
    ]
    query_lower = query.lower()
    matches: list[str] = []
    for root in roots:
        if not root.exists():
            continue
        for path in root.rglob("*"):
            if path.is_dir():
                continue
            if query_lower in path.name.lower():
                matches.append(str(path))
                if len(matches) >= limit:
                    return {"query": query, "matches": matches, "count": len(matches)}
    return {"query": query, "matches": matches, "count": len(matches)}


def official_learning_path() -> dict[str, Any]:
    return {
        "workspace_root": DEFAULT_WORKSPACE,
        "playground_root": DEFAULT_PLAYGROUND,
        "creo_base": DEFAULT_CREO_BASE,
        "first_steps": [
            "Run doctor and preflight until environment status is understandable.",
            "Search the offline knowledge base for the exact API you want to use.",
            "Read the matching official sample before editing bridge code.",
            "Build the Toolkit DLL and load the registration file in Creo.",
            "Validate one real feature path in Creo before expanding scope.",
        ],
        "priority_samples": [
            str(Path(DEFAULT_CREO_BASE) / "Common Files" / "protoolkit" / "protk_appls" / "pt_userguide" / "ptu_featcreat" / "UgSktFirstFeatureCreate.c"),
            str(Path(DEFAULT_CREO_BASE) / "Common Files" / "protoolkit" / "protk_appls" / "pt_examples" / "pt_feature" / "TestExtrude.c"),
            str(Path(DEFAULT_CREO_BASE) / "Common Files" / "protoolkit" / "protk_appls" / "pt_examples" / "pt_feature" / "SketchFeatureCreate.c"),
            str(Path(DEFAULT_WORKSPACE) / "knowledge_base" / "playbooks" / "2026-03-21_official_creo_toolkit_execution_runbook.md"),
        ],
        "bridge_source": str(Path(DEFAULT_WORKSPACE) / "src" / "codex_toolkit_bridge.c"),
        "recommended_commands": [
            "cli-anything-creo workspace status",
            "cli-anything-creo env doctor",
            "cli-anything-creo env preflight",
            "cli-anything-creo kb search ProFeatureWithoptionsCreate",
            "cli-anything-creo sample find TestExtrude",
            "cli-anything-creo env build",
            "cli-anything-creo plane queue --kind place",
        ],
    }


def read_pending_actions() -> dict[str, Any]:
    exists = os.path.isfile(DEFAULT_ACTIONS_FILE)
    content = _read_text(DEFAULT_ACTIONS_FILE) if exists else ""
    return {
        "queue_dir": DEFAULT_QUEUE_DIR,
        "actions_file": DEFAULT_ACTIONS_FILE,
        "exists": exists,
        "content": content,
        "lines": [line for line in content.splitlines() if line.strip()],
    }


def queue_actions(lines: list[str], context: dict[str, Any] | None = None) -> dict[str, Any]:
    os.makedirs(DEFAULT_QUEUE_DIR, exist_ok=True)
    normalized = [line if line.endswith(";") else f"{line};" for line in lines]
    with open(DEFAULT_ACTIONS_FILE, "w", encoding="ascii", errors="strict") as f:
        f.write("\n".join(normalized) + "\n")
    if context is not None:
        with open(DEFAULT_CONTEXT_FILE, "w", encoding="utf-8") as f:
            json.dump(context, f, indent=2, ensure_ascii=False)
    return {
        "queue_dir": DEFAULT_QUEUE_DIR,
        "actions_file": DEFAULT_ACTIONS_FILE,
        "context_file": DEFAULT_CONTEXT_FILE,
        "actions": normalized,
        "count": len(normalized),
    }


def queue_plane_action(kind: str, include_analyze: bool = True) -> dict[str, Any]:
    normalized_kind = kind.strip().lower()
    mapping = {
        "place": "test_custom_plane_place",
        "orient": "test_custom_plane_orient",
        "aux": "test_custom_plane_aux",
        "all": "test_custom_planes",
    }
    if normalized_kind not in mapping:
        raise ValueError("kind must be one of: place, orient, aux, all")

    lines: list[str] = []
    if include_analyze:
        lines.append("action=analyze_current_solid")
    lines.append(f"action={mapping[normalized_kind]}")

    context = {
        "source": "cli-anything-creo",
        "intent": "queue_datum_plane_validation",
        "kind": normalized_kind,
        "note": "Load the Toolkit app in Creo, then trigger the pending job execution path from the Codex Toolkit UI.",
    }
    result = queue_actions(lines, context=context)
    result["kind"] = normalized_kind
    result["recognized_action"] = mapping[normalized_kind]
    return result


def queue_named_datum_plane(reference: str, offset: float, include_analyze: bool = True) -> dict[str, Any]:
    normalized_reference = reference.strip().upper()
    if not normalized_reference:
        raise ValueError("reference must not be empty")
    if normalized_reference not in SAFE_DATUM_REFERENCES:
        supported = ", ".join(sorted(SAFE_DATUM_REFERENCES))
        raise ValueError(f"reference must be one of: {supported}")
    if not (-1000000.0 < offset < 1000000.0):
        raise ValueError("offset must be a finite value within a safe range")
    lines: list[str] = []
    if include_analyze:
        lines.append("action=analyze_current_solid")
    lines.append(f"action=create_datum_plane;reference={normalized_reference};offset={offset:.3f}")
    context = {
        "source": "cli-anything-creo",
        "intent": "queue_named_datum_plane",
        "reference": normalized_reference,
        "offset": offset,
        "note": "This path is intentionally restricted to the safe default datum references FRONT, TOP, and RIGHT inside the active Creo model.",
    }
    result = queue_actions(lines, context=context)
    result["reference"] = normalized_reference
    result["offset"] = offset
    result["recognized_action"] = "create_datum_plane"
    return result
