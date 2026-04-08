from __future__ import annotations

import json
import os
import shutil
import subprocess
import sys

from cli_anything.creo.utils import creo_backend as backend


def _resolve_cli(name: str) -> list[str]:
    force = os.environ.get("CLI_ANYTHING_FORCE_INSTALLED", "").strip() == "1"
    path = shutil.which(name)
    if path:
        return [path]
    if force:
        raise RuntimeError(f"{name} not found in PATH. Install with: pip install -e .")
    return [sys.executable, "-m", "cli_anything.creo"]


class TestBackend:
    def test_workspace_status_real(self) -> None:
        result = backend.workspace_status()
        assert result["exists"] is True
        assert result["knowledge_base_exists"] is True

    def test_registry_show_real(self) -> None:
        result = backend.registration_status()
        assert result["workspace"]["exists"] is True
        assert result["system"]["exists"] is True

    def test_kb_search_real(self) -> None:
        result = backend.kb_search("ProFeatureWithoptionsCreate")
        assert result["ok"] is True
        assert "ProFeatureWithoptionsCreate" in result["stdout"]

    def test_doctor_real(self) -> None:
        result = backend.run_doctor()
        assert result["ok"] is True
        assert "report" in result
        assert "creo" in result["report"]

    def test_plane_queue_real(self) -> None:
        result = backend.queue_plane_action("place")
        assert result["count"] >= 1
        queued = backend.read_pending_actions()
        assert any("action=test_custom_plane_place" in line for line in queued["lines"])

    def test_named_plane_queue_real(self) -> None:
        result = backend.queue_named_datum_plane("FRONT", 6.0)
        assert result["recognized_action"] == "create_datum_plane"
        queued = backend.read_pending_actions()
        assert any("action=create_datum_plane;reference=FRONT;offset=6.000;" == line for line in queued["lines"])


class TestCLISubprocess:
    CLI_BASE = _resolve_cli("cli-anything-creo")

    def _run(self, args: list[str], check: bool = True) -> subprocess.CompletedProcess[str]:
        return subprocess.run(
            self.CLI_BASE + args,
            stdin=subprocess.DEVNULL,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            close_fds=False,
            check=check,
        )

    def test_help(self) -> None:
        result = self._run(["--help"])
        assert result.returncode == 0
        assert "cli-anything-creo" in result.stdout

    def test_workspace_status_json(self) -> None:
        result = self._run(["--json", "workspace", "status"])
        data = json.loads(result.stdout)
        assert data["exists"] is True

    def test_sample_find_json(self) -> None:
        result = self._run(["--json", "sample", "find", "TestExtrude"])
        data = json.loads(result.stdout)
        assert data["count"] >= 1

    def test_guide_next_json(self) -> None:
        result = self._run(["--json", "guide", "next"])
        data = json.loads(result.stdout)
        assert len(data["recommended_commands"]) >= 3

    def test_plane_queue_json(self) -> None:
        result = self._run(["--json", "plane", "queue", "--kind", "place"])
        data = json.loads(result.stdout)
        assert data["recognized_action"] == "test_custom_plane_place"

    def test_named_plane_queue_json(self) -> None:
        result = self._run(["--json", "plane", "queue", "--reference", "FRONT", "--offset", "6"])
        data = json.loads(result.stdout)
        assert data["recognized_action"] == "create_datum_plane"
        assert data["reference"] == "FRONT"

    def test_named_plane_queue_invalid_reference(self) -> None:
        result = self._run(["plane", "queue", "--reference", "SIDE", "--offset", "6"], check=False)
        assert result.returncode != 0
        assert "reference must be one of" in result.stderr
