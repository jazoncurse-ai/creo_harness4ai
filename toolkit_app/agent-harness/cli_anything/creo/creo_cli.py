from __future__ import annotations

import json
import shlex
import sys
from functools import wraps
from typing import Any

import click

from cli_anything.creo.core.session import Session
from cli_anything.creo.utils import creo_backend as backend
from cli_anything.creo.utils.repl_skin import ReplSkin


_session: Session | None = None
_json_output = False
_repl_mode = False


def get_session() -> Session:
    global _session
    if _session is None:
        _session = Session()
        _session.set_workspace(backend.DEFAULT_WORKSPACE)
    return _session


def emit(data: Any, message: str = "") -> None:
    encoding = (sys.stdout.encoding or "").lower()
    ensure_ascii = encoding != "utf-8"
    if _json_output:
        click.echo(json.dumps(data, indent=2, ensure_ascii=ensure_ascii, default=str))
        return
    if message:
        click.echo(message)
    click.echo(json.dumps(data, indent=2, ensure_ascii=ensure_ascii, default=str))


def handle_error(fn):
    @wraps(fn)
    def wrapper(*args, **kwargs):
        try:
            return fn(*args, **kwargs)
        except Exception as exc:  # noqa: BLE001
            if _json_output:
                click.echo(json.dumps({"error": str(exc)}, ensure_ascii=False), err=True)
            else:
                click.echo(f"Error: {exc}", err=True)
            if not _repl_mode:
                raise SystemExit(1)
    return wrapper


def _record(command_name: str, result: Any, query: str | None = None) -> None:
    sess = get_session()
    sess.snapshot(command_name)
    sess.record(command_name, result, query=query)


@click.group(invoke_without_command=True)
@click.option("--json", "use_json", is_flag=True, help="Output JSON.")
@click.pass_context
def cli(ctx: click.Context, use_json: bool) -> None:
    global _json_output
    _json_output = use_json
    if ctx.invoked_subcommand is None:
        ctx.invoke(repl)


@cli.group("workspace")
def workspace_group() -> None:
    pass


@workspace_group.command("status")
@handle_error
def workspace_status_cmd() -> None:
    result = backend.workspace_status()
    _record("workspace status", result)
    emit(result, "Workspace status:")


@workspace_group.command("history")
@handle_error
def workspace_history_cmd() -> None:
    emit(get_session().list_history(), "History:")


@workspace_group.command("undo")
@handle_error
def workspace_undo_cmd() -> None:
    emit({"undone": get_session().undo()}, "Undo:")


@workspace_group.command("redo")
@handle_error
def workspace_redo_cmd() -> None:
    emit({"redone": get_session().redo()}, "Redo:")


@workspace_group.command("session")
@click.option("--output", "-o", required=True, type=click.Path())
@handle_error
def workspace_session_cmd(output: str) -> None:
    emit({"saved_to": get_session().save(output)}, "Session saved:")


@cli.group("env")
def env_group() -> None:
    pass


@env_group.command("doctor")
@handle_error
def env_doctor_cmd() -> None:
    result = backend.run_doctor()
    _record("env doctor", result)
    emit(result, "Doctor result:")


@env_group.command("preflight")
@handle_error
def env_preflight_cmd() -> None:
    result = backend.run_preflight()
    _record("env preflight", result)
    emit(result, "Preflight result:")


@env_group.command("build")
@handle_error
def env_build_cmd() -> None:
    result = backend.build_toolkit()
    _record("env build", result)
    emit(result, "Build result:")


@cli.group("kb")
def kb_group() -> None:
    pass


@kb_group.command("search")
@click.argument("query")
@handle_error
def kb_search_cmd(query: str) -> None:
    result = backend.kb_search(query)
    _record("kb search", result, query=query)
    emit(result, "Knowledge base search:")


@cli.group("sample")
def sample_group() -> None:
    pass


@sample_group.command("find")
@click.argument("query")
@click.option("--limit", default=10, show_default=True, type=int)
@handle_error
def sample_find_cmd(query: str, limit: int) -> None:
    result = backend.find_samples(query, limit=limit)
    _record("sample find", result, query=query)
    emit(result, "Sample matches:")


@cli.group("registry")
def registry_group() -> None:
    pass


@registry_group.command("show")
@handle_error
def registry_show_cmd() -> None:
    result = backend.registration_status()
    _record("registry show", result)
    emit(result, "Registration status:")


@cli.group("plane")
def plane_group() -> None:
    pass


@plane_group.command("queue")
@click.option(
    "--kind",
    type=click.Choice(["place", "orient", "aux", "all"], case_sensitive=False),
    default=None,
)
@click.option("--reference", type=str, help="Named reference plane or planar surface, for example FRONT/TOP/RIGHT.")
@click.option("--offset", type=float, default=5.0, show_default=True, help="Offset distance for create_datum_plane.")
@click.option("--no-analyze", is_flag=True, help="Skip analyze_current_solid pre-step.")
@handle_error
def plane_queue_cmd(kind: str | None, reference: str | None, offset: float, no_analyze: bool) -> None:
    if reference:
        result = backend.queue_named_datum_plane(reference, offset, include_analyze=not no_analyze)
        query = reference
    else:
        selected_kind = kind or "place"
        result = backend.queue_plane_action(selected_kind, include_analyze=not no_analyze)
        query = selected_kind
    _record("plane queue", result, query=query)
    emit(result, "Plane action queued:")


@plane_group.command("show-queue")
@handle_error
def plane_show_queue_cmd() -> None:
    result = backend.read_pending_actions()
    _record("plane show-queue", result)
    emit(result, "Pending actions:")


@cli.group("guide")
def guide_group() -> None:
    pass


@guide_group.command("next")
@handle_error
def guide_next_cmd() -> None:
    result = backend.official_learning_path()
    _record("guide next", result)
    emit(result, "Recommended path:")


@cli.command("status")
@handle_error
def status_cmd() -> None:
    emit(get_session().status(), "Session status:")


@cli.command("repl")
@handle_error
def repl() -> None:
    global _repl_mode
    _repl_mode = True
    skin = ReplSkin("creo", version="1.0.0")
    skin.print_banner()
    commands = {
        "workspace status": "Show local Toolkit workspace readiness",
        "env doctor": "Run toolkit doctor and load doctor-report.json",
        "env preflight": "Run preflight checks and registration generation",
        "env build": "Build and publish the Toolkit DLL",
        "kb search <api>": "Search offline official knowledge base",
        "sample find <name>": "Find official sample files by name",
        "registry show": "Show workspace/system protk.dat status",
        "guide next": "Show the recommended official learning path",
        "status": "Show current session state",
        "quit": "Exit REPL",
    }
    while True:
        try:
            line = input(skin.prompt("toolkit")).strip()
        except EOFError:
            break
        if not line:
            continue
        if line in {"quit", "exit"}:
            break
        if line == "help":
            skin.help(commands)
            continue
        argv = shlex.split(line)
        try:
            cli.main(args=argv, prog_name="cli-anything-creo", standalone_mode=False)
        except SystemExit:
            continue
        except Exception as exc:  # noqa: BLE001
            skin.error(str(exc))
    skin.print_goodbye()


def main() -> None:
    cli.main(args=sys.argv[1:], prog_name="cli-anything-creo")
