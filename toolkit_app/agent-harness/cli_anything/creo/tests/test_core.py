from __future__ import annotations

import json
from pathlib import Path

from cli_anything.creo.core.session import Session
from cli_anything.creo.utils import creo_backend as backend


def test_session_default_status() -> None:
    session = Session()
    status = session.status()
    assert status["workspace_root"] is None
    assert status["undo_depth"] == 0


def test_session_record_and_undo_redo() -> None:
    session = Session()
    session.set_workspace("C:/tmp/workspace")
    session.snapshot("before record")
    session.record("kb search", {"ok": True}, query="ProMdlCurrentGet")
    assert session.state["last_query"] == "ProMdlCurrentGet"
    assert session.undo() == "before record"
    assert session.state["last_query"] is None
    assert session.redo() == "before record"
    assert session.state["last_query"] == "ProMdlCurrentGet"


def test_session_save(tmp_path: Path) -> None:
    session = Session()
    session.set_workspace("C:/tmp/workspace")
    session.record("workspace status", {"ok": True})
    output = tmp_path / "session.json"
    saved = session.save(str(output))
    assert Path(saved).is_file()
    data = json.loads(output.read_text(encoding="utf-8"))
    assert data["state"]["last_command"] == "workspace status"


def test_parse_registration_file(tmp_path: Path) -> None:
    reg = tmp_path / "protk.dat"
    reg.write_text(
        "NAME Demo\nEXEC_FILE C:\\demo\\toolkit.dll\nTEXT_DIR C:\\demo\\text\nEND\n",
        encoding="utf-8",
    )
    info = backend.parse_registration_file(str(reg))
    assert info["exists"] is True
    assert info["name"] == "Demo"
    assert info["exec_file"] == "C:\\demo\\toolkit.dll"


def test_workspace_status_structure() -> None:
    status = backend.workspace_status()
    assert "knowledge_base_exists" in status
    assert "bridge_source_exists" in status


def test_official_learning_path_structure() -> None:
    guide = backend.official_learning_path()
    assert len(guide["priority_samples"]) >= 3
    assert any("TestExtrude.c" in path for path in guide["priority_samples"])


def test_find_samples_returns_shape() -> None:
    result = backend.find_samples("TestExtrude", limit=3)
    assert result["query"] == "TestExtrude"
    assert "matches" in result


def test_queue_plane_action_writes_queue() -> None:
    result = backend.queue_plane_action("place")
    assert result["recognized_action"] == "test_custom_plane_place"
    queued = backend.read_pending_actions()
    assert any("action=test_custom_plane_place" in line for line in queued["lines"])


def test_queue_named_datum_plane_writes_queue() -> None:
    result = backend.queue_named_datum_plane("FRONT", 7.5)
    assert result["recognized_action"] == "create_datum_plane"
    queued = backend.read_pending_actions()
    assert any("action=create_datum_plane;reference=FRONT;offset=7.500;" == line for line in queued["lines"])


def test_queue_named_datum_plane_rejects_unsafe_reference() -> None:
    try:
        backend.queue_named_datum_plane("SIDE", 7.5)
    except ValueError as exc:
        assert "FRONT" in str(exc)
    else:
        raise AssertionError("expected ValueError for unsupported datum reference")
