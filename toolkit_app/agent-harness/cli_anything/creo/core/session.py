from __future__ import annotations

import copy
import json
import os
import time
from typing import Any


def _save_json(path: str, data: Any) -> None:
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    with open(path, "w", encoding="utf-8") as f:
        json.dump(data, f, indent=2, ensure_ascii=False)


class Session:
    MAX_UNDO = 50

    def __init__(self) -> None:
        self.state = {
            "workspace_root": None,
            "last_query": None,
            "last_command": None,
            "last_result": None,
        }
        self._undo_stack: list[dict[str, Any]] = []
        self._redo_stack: list[dict[str, Any]] = []
        self._modified = False

    def set_workspace(self, workspace_root: str) -> None:
        self.state["workspace_root"] = os.path.abspath(workspace_root)
        self._modified = True

    def snapshot(self, description: str = "") -> None:
        entry = {
            "timestamp": time.time(),
            "description": description,
            "state": copy.deepcopy(self.state),
        }
        self._undo_stack.append(entry)
        if len(self._undo_stack) > self.MAX_UNDO:
            self._undo_stack.pop(0)
        self._redo_stack.clear()

    def record(self, command: str, result: Any, query: str | None = None) -> None:
        self.state["last_command"] = command
        self.state["last_result"] = result
        if query is not None:
            self.state["last_query"] = query
        self._modified = True

    def undo(self) -> str | None:
        if not self._undo_stack:
            return None
        self._redo_stack.append(
            {
                "timestamp": time.time(),
                "description": self._undo_stack[-1]["description"],
                "state": copy.deepcopy(self.state),
            }
        )
        entry = self._undo_stack.pop()
        self.state = entry["state"]
        self._modified = True
        return entry["description"]

    def redo(self) -> str | None:
        if not self._redo_stack:
            return None
        self._undo_stack.append(
            {
                "timestamp": time.time(),
                "description": self._redo_stack[-1]["description"],
                "state": copy.deepcopy(self.state),
            }
        )
        entry = self._redo_stack.pop()
        self.state = entry["state"]
        self._modified = True
        return entry["description"]

    def status(self) -> dict[str, Any]:
        return {
            "workspace_root": self.state["workspace_root"],
            "last_query": self.state["last_query"],
            "last_command": self.state["last_command"],
            "modified": self._modified,
            "undo_depth": len(self._undo_stack),
            "redo_depth": len(self._redo_stack),
        }

    def list_history(self) -> list[dict[str, Any]]:
        return [
            {
                "index": i,
                "timestamp": entry["timestamp"],
                "description": entry["description"],
            }
            for i, entry in reversed(list(enumerate(self._undo_stack)))
        ]

    def save(self, path: str) -> str:
        save_path = os.path.abspath(path)
        _save_json(
            save_path,
            {
                "state": self.state,
                "undo_depth": len(self._undo_stack),
                "redo_depth": len(self._redo_stack),
            },
        )
        self._modified = False
        return save_path
