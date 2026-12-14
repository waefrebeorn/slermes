#!/usr/bin/env python3
"""Resolve a quarry (upstream Python) source file that has moved, been renamed, or become a package.

Oracles used to hardcode `SRC = PYROOT + "/tools/mcp_tool_common.py"`. When upstream moves a module into a
package, splits it, or deletes it, that path stops existing and the oracle dies with FileNotFoundError --
which grades as SILENT and looks like a broken port rather than a stale measurement.

`quarry_src(rel)` takes the OLD relative path and returns the current absolute path, or raises with the
candidates it considered so the failure names the real problem.
"""
from __future__ import annotations

import functools
import importlib
import os
import re
import subprocess
import sys
from pathlib import Path

def _default_quarry():
    _env = os.environ.get("SLERMES_QUARRY")
    if _env:
        return _env
    _here = os.path.dirname(os.path.abspath(__file__))
    for _up in range(4):
        _cand = os.path.join(os.path.dirname(_here), "hermes-agent")
        if os.path.isdir(_cand):
            return _cand
        _here = os.path.dirname(_here)
    return os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent")


QUARRY = _default_quarry()

# Explicit renames: old relative path -> new relative path. Add a line when upstream moves something;
# do not guess at these, the git history is the source of truth (`git log --oneline --diff-filter=D -- <path>`).
def _moves_map() -> dict:
    """The quarry's OWN move table: hermes_agent/compat/moves.py -> {"tools.x": "tools.y", ...}.

    Parsed with ast, not imported: the file is deliberately plain dicts so that a process from an older
    release can read it, and importing it would pull the whole compat package into every oracle.
    Read once (lru_cache) and preferred over the hand-kept table below, because a hand-kept table is
    always a release behind -- which is exactly how 90 areas went SILENT on missing files.
    """
    import ast

    path = os.path.join(QUARRY, "hermes_agent", "compat", "moves.py")
    if not os.path.isfile(path):
        return {}
    try:
        tree = ast.parse(open(path, encoding="utf-8").read())
    except Exception:
        return {}
    out = {}
    for node in ast.walk(tree):
        # `MOVES: dict[str, str] = {...}` is an AnnAssign, not an Assign -- matching only Assign
        # silently returned an empty table and every moved module kept grading SILENT.
        targets = []
        if isinstance(node, ast.Assign):
            targets = node.targets
        elif isinstance(node, ast.AnnAssign):
            targets = [node.target]
        if targets and any(isinstance(t, ast.Name) and t.id == "MOVES" for t in targets):
            try:
                out = ast.literal_eval(node.value)
            except Exception:
                out = {}
            break
    return {k: v for k, v in out.items() if isinstance(k, str) and isinstance(v, str)}


def _moves_paths() -> dict:
    """Same table, in path form: "tools/x.py" -> "tools/y.py" (dotted -> file, dots meant "/")."""
    paths = {}
    for old, new in _moves_map().items():
        paths[old.replace(".", "/") + ".py"] = new.replace(".", "/") + ".py"
    return paths


RENAMES = {
    # hermes_cli/plugins_settings.py -> a package, one module per job (settings UI, CLI verbs, field specs).
    # The basename fallback cannot help here: a directory means no file named plugins_settings.py exists anywhere.
    "hermes_cli/plugins_settings.py": "hermes_cli/plugins_settings/__init__.py",
    # tools/wake_word_engines.py -> speech/wake_word/engines.py  (moved into a package AND renamed inside it,
    # so neither the old path nor the old basename resolves).
    "tools/wake_word_engines.py": "speech/wake_word/engines.py",
    # tools/xai_http.py -> plugins/image_gen/xai/storage.py (_coerce_expires_after kept its body, lost its
    # module when the xai image generator moved out of tools/ into its own plugin package).
    "tools/xai_http.py": "plugins/image_gen/xai/storage.py",
    # agent/tool_progress_relay.py was an intermediate home; the table in hermes_agent/compat/moves.py
    # carries tools/tool_progress_relay.py -> tools/context.py.
    "agent/tool_progress_relay.py": "tools/context.py",
    # agent/gemini_native_adapter.py -> plugins/model-providers/google/native_adapter.py (the Gemini transport moved
    # into the provider plugin package; 49 top-level defs followed it, and the old basename exists nowhere).
    "agent/gemini_native_adapter.py": "plugins/model-providers/google/native_adapter.py",
    # tools/mcp_tool_*.py  ->  tools/mcp/*.py   (module became a package)
    "tools/mcp_tool_common.py": "tools/mcp/common.py",
    "tools/mcp_tool_config.py": "tools/mcp/config.py",
    "tools/mcp_tool_content.py": "tools/mcp/content.py",
    "tools/mcp_tool_costs.py": "tools/mcp/costs.py",
    "tools/mcp_tool_errors.py": "tools/mcp/errors.py",
    "tools/mcp_tool_events.py": "tools/mcp/events.py",
    "tools/mcp_tool_handlers.py": "tools/mcp/handlers.py",
    "tools/mcp_tool_health.py": "tools/mcp/health.py",
    "tools/mcp_tool_lifecycle.py": "tools/mcp/lifecycle.py",
    "tools/mcp_tool_loop.py": "tools/mcp/loop.py",
    "tools/mcp_tool_node_abi.py": "tools/mcp/node_abi.py",
    "tools/mcp_tool_registration.py": "tools/mcp/registration.py",
    "tools/mcp_tool_sampling.py": "tools/mcp/sampling.py",
    "tools/mcp_tool_schema.py": "tools/mcp/schema.py",
    "tools/mcp_tool_scope.py": "tools/mcp/scope.py",
    "tools/mcp_tool_server_run.py": "tools/mcp/server_run.py",
    "tools/mcp_tool_transport.py": "tools/mcp/transport.py",
    "tools/mcp_liveness.py": "tools/mcp/liveness.py",
    "tools/mcp_oauth_device.py": "tools/mcp/oauth_device.py",
    "tools/mcp_oauth_provider.py": "tools/mcp/oauth_provider.py",
    # tools/transcription_*.py -> speech/transcription/*.py
    "tools/transcription_audio.py": "speech/transcription/audio.py",
    "tools/transcription_cloud.py": "speech/transcription/cloud.py",
    "tools/transcription_command.py": "speech/transcription/command.py",
    # 42866787a1 renamed it: the constants/envelopes module became ``settings`` (the package
    # __init__ is a docstring only, so the old row resolved to a file with none of the names).
    "tools/transcription_common.py": "speech/transcription/settings.py",
    "tools/transcription_chunking.py": "speech/transcription/chunking.py",
    "tools/transcription_whisper_cpp.py": "speech/transcription/whisper_cpp.py",
    "tools/transcription_local.py": "speech/transcription/local.py",
    "tools/transcription_streaming.py": "speech/transcription/streaming.py",
    "tools/stt_lease.py": "speech/transcription/lease.py",
    # tools/tts_tool_*.py -> speech/synthesis/*.py
    "tools/tts_tool_delivery.py": "speech/synthesis/delivery.py",
    "tools/tts_tool_lifecycle.py": "speech/synthesis/lifecycle.py",
    "tools/tts_tool_local.py": "speech/synthesis/local.py",
    "tools/tts_tool_openai.py": "speech/synthesis/openai_compatible.py",
    "tools/tts_tool_plugins.py": "speech/synthesis/plugins.py",
    "tools/tts_tool_providers.py": "speech/synthesis/providers.py",
    "tools/tts_tool_speaker.py": "speech/synthesis/speaker.py",
    "tools/tts_command_provider.py": "speech/command_provider.py",
    "tools/neutts_synth.py": "speech/synthesis/neutts_synth.py",
    "tools/voice_live.py": "speech/voice/live.py",
    "tools/voice_mode_transcript.py": "speech/voice_mode_transcript.py",
    # single module -> package
    "hermes_cli/left_core_migration.py": "hermes_cli/left_core_migration/__init__.py",
    # refactor(browser) 55866ee0fb: tools/ -> browser/
    "tools/browser_launcher.py": "browser/launcher.py",
    "tools/browser_lightpanda.py": "browser/lightpanda.py",
    "tools/browser_session_cdp.py": "browser/session_cdp.py",
    "tools/browser_session_sandbox.py": "browser/session_sandbox.py",
    "tools/browser_session_real_profile.py": "browser/session_real_profile.py",
    "tools/browser_supervisor_frames.py": "browser/supervisor_frames.py",
    # 55866ee0fb also lifted the Bot Desktop's browser out of tools/bot_desktop/ (R093 rename).
    "tools/bot_desktop/browser.py": "browser/desktop_profile.py",
    # refactor(agent) 4ae91d1a13: the delegation runtime -> agent/subagents/
    "tools/delegate_tool_child_run.py": "agent/subagents/child_run.py",
    "tools/delegate_tool_config.py": "agent/subagents/config.py",
    "tools/delegate_tool_continue.py": "agent/subagents/continuation.py",
    "tools/delegate_tool_dispatch.py": "agent/subagents/spawn.py",
    "tools/delegate_tool_auto_resume.py": "agent/subagents/auto_resume.py",
    "tools/delegate_tool_prefix_gate.py": "agent/subagents/prefix_gate.py",
    "tools/delegate_tool_progress.py": "agent/subagents/progress.py",
    "tools/delegate_tool_registry.py": "agent/subagents/registry.py",
    "tools/delegate_tool_results.py": "agent/subagents/results.py",
    "tools/delegate_tool_resumable.py": "agent/subagents/resumable.py",
    "tools/delegate_tool_routes.py": "agent/subagents/routes.py",
    "tools/delegate_tool_sessions.py": "agent/subagents/sessions.py",
    "tools/delegate_tool_toolsets.py": "agent/subagents/toolsets.py",
    "tools/delegate_tool_tuning.py": "agent/subagents/tuning.py",
    "tools/delegation_redaction.py": "agent/subagents/redaction.py",
    # upstream 4ae91d1a13 "the delegation runtime moves to agent/subagents/" (R098/R095/R098):
    #   tools/async_delegation.py        -> agent/subagents/background.py
    #   tools/delegate_tool_dispatch.py  -> agent/subagents/batch.py
    #   tools/delegate_tool_child_run.py -> agent/subagents/child_run.py
    "tools/async_delegation.py": "agent/subagents/background.py",
    "tools/delegate_tool_dispatch.py": "agent/subagents/batch.py",
    "tools/delegate_tool_child_run.py": "agent/subagents/child_run.py",
    "tools/async_delegation_recovery_hints.py": "agent/subagents/recovery_hints.py",
    "tools/async_delegation_worker.py": "agent/subagents/worker_ledger.py",
    # R099 in 4ae91d1a13: the notice renderer followed the completion-notice package, not the CLI.
    "tools/process_registry_notifications.py": "agent/completion_notices/rendering.py",
    # merged into a neighbouring module
    "tools/tool_output_truncate.py": "tools/results.py",
    # refactor(providers) 5829608b49: gemini + solstice -> the bundled google plugin
    "plugins/model-providers/gemini/client.py": "plugins/model-providers/google/client.py",
    "plugins/model-providers/gemini/interactions.py": "plugins/model-providers/google/interactions.py",
    "plugins/model-providers/solstice/auth.py": "plugins/model-providers/google/account_auth.py",
}


@functools.lru_cache(maxsize=1)
@functools.lru_cache(maxsize=1)
def _tracked() -> tuple[str, ...]:
    """Every tracked .py under the quarry, relative, forward slashes.

    Spawns the PORTABLE git with a NATIVE -C path. Two traps cost a lot of time here: the sparse
    `git` on PATH is reached through a WindowsApps shim that raises PermissionError [WinError 5]
    (which made six areas fail for no reason of their own), and an os.walk fallback over the whole
    checked-out tree takes >120 s, which would slow every oracle down. The result is cached per
    process, so the cost is paid once.
    """
    import subprocess as _sp

    native_root = os.path.abspath(QUARRY).replace(os.sep, "/")
    portables = [
        str(Path.home() / "AppData" / "Local" / "hermes" / "tools" / "git-2.53.0-win32-x64" / "mingw64" / "bin" / "git.exe"),
        str(Path.home() / "AppData" / "Local" / "hermes" / "tools" / "git-2.53.0-win32-x64" / "mingw64" / "cmd" / "git.exe"),
    ]
    exec_path = str(Path.home() / "AppData" / "Local" / "hermes" / "tools" / "git-2.53.0-win32-x64" / "mingw64" / "libexec" / "git-core")
    env = dict(os.environ)
    if os.path.isdir(exec_path):
        env["GIT_EXEC_PATH"] = exec_path
    env.pop("GIT_CONFIG_GLOBAL", None)
    env.pop("GIT_CONFIG_SYSTEM", None)
    for exe in portables + ["git"]:
        try:
            out = _sp.run([exe, "-C", native_root, "ls-files", "*.py"],
                          capture_output=True, text=True, timeout=120, env=env)
            if out.returncode == 0 and out.stdout.strip():
                return tuple(out.stdout.split())
        except Exception:
            continue
    found = []
    skip = {".git", "__pycache__", ".venv", "node_modules", ".mypy_cache", ".pytest_cache", "dist", "build"}
    for root, dirs, files in os.walk(QUARRY):
        dirs[:] = [d for d in dirs if d not in skip]
        for f in files:
            if f.endswith(".py"):
                rel = os.path.relpath(os.path.join(root, f), QUARRY)
                found.append(rel.replace(os.sep, "/"))
    return tuple(sorted(found))


@functools.lru_cache(maxsize=1)
def ensure_packages() -> bool:
    """Point the quarry's top-level packages at their real directories.

    A moved module imports its new siblings (`from tools.mcp.common import ...`,
    `from agent.subagents.registry import ...`). If sys.modules already holds a STUB for `tools` with
    `__path__ = []`, that import dies with "No module named 'tools.mcp'" and the area grades SILENT
    even though the file was found. Registering the real directory first is what makes the resolution
    in `quarry_src` usable.
    """
    import types

    qroot = os.path.abspath(QUARRY)
    # The quarry must be FIRST: this box also has a bundled hermes payload and installed copies on
    # sys.path, and whichever is earlier answers `import utils`.
    if not sys.path or os.path.abspath(sys.path[0]) != qroot:
        sys.path.insert(0, qroot)
    for name in ("tools", "agent", "speech", "browser", "plugins", "gateway",
                 "hermes_cli", "utils", "persistence", "providers"):
        d = os.path.join(QUARRY, name)
        if not os.path.isdir(d):
            continue
        mod = sys.modules.get(name)
        if mod is not None:
            # Evicting an install-resolved copy is the point: `from utils import env_var_enabled`
            # binds to whatever module object is already in sys.modules, so a copy from
            # AppData/Local/hermes/installs/... keeps answering with ITS attribute set no matter
            # what __path__ says (the import-order trap, seen as ImportError: cannot import name
            # 'env_var_enabled' from 'utils').
            f = getattr(mod, "__file__", None)
            if f and not os.path.abspath(f).startswith(qroot):
                del sys.modules[name]
                mod = None
        if mod is None:
            # Import the REAL quarry package: a bare ModuleType has no attributes, so
            # `from utils import env_var_enabled` would still fail against a stub.
            try:
                mod = importlib.import_module(name)
            except Exception:
                mod = types.ModuleType(name)
                sys.modules[name] = mod
        path = [p for p in (getattr(mod, "__path__", None) or []) if p]
        if d not in path:
            path.insert(0, d)
        try:
            mod.__path__ = path
        except Exception:
            pass
    return True


# `tools/*.py` is no longer code: 16 of them are forwarding shims emitted by the quarry's own
# scripts/move/generate_shims.py ("moved to ``tools.results``"), ~1.6 KB each. An oracle whose SRC resolves to a shim
# parses it, finds no defs, and reports 0 cases green -- mcp_oauth_flow died exactly this way on the 1,632-byte
# tools/mcp_oauth.py while the real tools/mcp/oauth.py is 68 KB. Resolving through the shim is the same kind of fix as
# following a rename, so it belongs here and not in 16 oracles.
_SHIM_MARKER = "Generated by scripts/move/generate_shims.py"


def _follow_shim(full: str) -> str:
    """Return the module a forwarding shim points at, or *full* when it is real code."""
    try:
        head = open(full, encoding="utf-8", errors="replace").read(2400)
    except OSError:
        return full
    if _SHIM_MARKER not in head:
        return full
    m = re.search(r"moved to ``([\w\.]+)``", head)
    if not m:
        return full
    stem = m.group(1).replace(".", "/")
    for cand in (stem + ".py", stem + "/__init__.py"):
        path = os.path.join(QUARRY, cand)
        if os.path.isfile(path):
            return path
    return full


def quarry_src(rel: str) -> str:
    """Absolute path of *rel* (a path relative to the quarry root) in its CURRENT location."""
    ensure_packages()
    rel = rel.replace("\\", "/").lstrip("/")
    # The quarry's own table wins: it is maintained upstream, in release order, and cannot lag.
    for cand in (_moves_paths().get(rel), RENAMES.get(rel), rel):
        if not cand:
            continue
        full = os.path.join(QUARRY, cand)
        if os.path.isfile(full):
            return _follow_shim(full).replace("\\", "/")
    base = os.path.basename(rel)
    matches = [f for f in _tracked() if os.path.basename(f) == base]
    if len(matches) == 1:
        return _follow_shim(os.path.join(QUARRY, matches[0])).replace("\\", "/")
    raise FileNotFoundError(
        f"quarry_src: {rel} is gone from {QUARRY}; add a RENAMES entry. "
        f"candidates by basename: {matches[:6] or '<none>'} (see: git log --diff-filter=D -- {rel})")

def _defines(path: str, name: str) -> bool:
    """True when *path* declares a function/class named *name* at any nesting level."""
    import ast

    try:
        tree = ast.parse(open(path, encoding="utf-8").read())
    except (OSError, SyntaxError):
        return False
    for node in ast.walk(tree):
        if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef, ast.ClassDef)) and node.name == name:
            return True
    return False


def quarry_def_src(rel: str, name: str) -> str:
    """Absolute path of the quarry file that currently DEFINES *name*.

    `quarry_src()` answers "where is this MODULE", which is a different question: `edit_message()`
    stayed in the discord adapter while the slash-command helpers moved into a sibling module
    (`adapter.py` -> `adapter_command_sync.py`, upstream c1a3cb0e83 "move slash-command registry
    diff into adapter_command_sync", code moved unchanged). The path still resolves, so the oracle
    loads fine and then dies with `missing defs: ['_normalize_permissions']` -- a def move wearing
    the costume of a port defect. Same for `_hm_cmd_egress`, which did not move at all: f2b19fd37c
    retired the folded `/egress` command and deleted its handler.

    Search order: the declaring module, then every sibling file in its package directory (the module
    was split, not deleted). Raise with the searched set when nothing declares it, so a deletion is
    distinguishable from a move without reading git.
    """
    import glob

    first = quarry_src(rel)
    if _defines(first, name):
        return first
    pkg = os.path.dirname(first)
    siblings = sorted(p for p in glob.glob(os.path.join(pkg, "*.py")) if p != first)
    for path in siblings:
        if _defines(path, name):
            return path.replace("\\", "/")
    raise FileNotFoundError(
        f"quarry_def_src: no def {name!r} in {rel} or its {len(siblings)} package sibling(s) "
        f"under {pkg}; it was deleted, not moved (check: git log -S'def {name}' -- {rel})")


def quarry_stub(name: str, **overrides):
    """A module stub that STARTS with the real quarry module's attributes.

    Oracles hand-build stubs (`m = types.ModuleType("utils")`) and populate only the seams they knew
    about. When upstream adds `from utils import publish_new_file` to the reference, the stub is one
    attribute short and the area dies with ImportError before any case runs -- 38 areas in one census.
    Copying the real attribute set first, then applying the oracle's overrides, keeps the seam
    behaviour while making every symbol the reference imports resolvable.
    """
    import importlib
    import types

    ensure_packages()
    mod = types.ModuleType(name)
    try:
        real = importlib.import_module(name)
        # Copy dunders too: `__release_date__` / `__version__` are real module attributes the
        # reference imports (`from hermes_cli import __release_date__`), and skipping them left the
        # stub one short exactly as before. Only the import machinery's own slots are excluded.
        _skip = {"__name__", "__file__", "__loader__", "__spec__", "__path__",
                 "__builtins__", "__cached__", "__package__", "__doc__"}
        for k, v in vars(real).items():
            if k in _skip:
                continue
            try:
                setattr(mod, k, v)
            except Exception:
                pass
        mod.__path__ = getattr(real, "__path__", [])
    except Exception:
        pass
    for k, v in overrides.items():
        setattr(mod, k, v)
    return mod
