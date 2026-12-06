#!/usr/bin/env python3
"""Differential oracle for tools/delegate_tool_dispatch.py (gate w16_delegateto_2d04d4)."""
import contextlib
import importlib.util
import json
import sys
import types
import os

try:
    sys.stdin.reconfigure(encoding="utf-8", errors="replace")
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
except (ValueError, OSError):
    pass

QUARRY = os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent")
G = "w16_delegateto_2d04d4"
sys.path.insert(0, QUARRY)


def pkg(name):
    m = types.ModuleType(name)
    m.__path__ = [QUARRY + "/" + name.replace(".", "/")]
    sys.modules[name] = m
    return m


class _StubModule(types.ModuleType):
    """A stub that answers ANY missing attribute with noop.

    `from agent.subagents.config import _get_inherit_mcp_toolsets` is a hard ImportError on a plain ModuleType whose
    attribute list is out of date -- and this surface is renamed often upstream, so a hand-written list is always one
    split behind. Answering with noop keeps the seam open: the collaborators these areas care about are always set
    explicitly, and anything else is an uninteresting side effect that the cases do not drive. Dunders must still raise,
    or the import machinery itself breaks on __path__/__all__.
    """

    def __getattr__(self, name):
        if name.startswith("__"):
            raise AttributeError(name)
        return noop


def stub(name, **attrs):
    m = _StubModule(name)
    for k, v in attrs.items():
        setattr(m, k, v)
    sys.modules[name] = m
    return m


def load(name, rel):
    spec = importlib.util.spec_from_file_location(name, QUARRY + "/" + rel)
    mod = importlib.util.module_from_spec(spec)
    sys.modules[name] = mod
    spec.loader.exec_module(mod)
    return mod


pkg("tools")
pkg("hermes_cli")
pkg("hermes_cli.observability")
pkg("gateway")
noop = lambda *a, **k: None
stub("hermes_cli.observability.shared_metrics_loop",
     begin_delegation_run=noop, finish_delegation_unit=noop)
stub("tools.async_delegation",
     _new_delegation_id=lambda: "d", record_unit_child=noop,
     _current_origin_session_id=lambda: "",
     dispatch_async_delegation_batch=lambda **k: {}, push_task_failure_notice=noop)
# spawn.py imports its whole child_run surface at module level (child_run.py:28-32). The stub must supply every name
# it asks for -- an empty ModuleType under an existing module name is exactly the "cannot import name ... (unknown
# location)" failure, which grades the area SILENT rather than red.
stub("agent.subagents.child_run",
     _ChildRun=type("_ChildRun", (), {}),
     _attach_child=noop, _close_child=noop, _detach_child=noop,
     _build_child_goal_message=noop, _build_result_entry=lambda *a, **k: {},
     _dump_subagent_timeout_diagnostic=noop, _lease_child_credential=noop,
     _merge_late_steer=noop, _register_child=noop, _reserve_child_transcript=noop,
     _Heartbeat=type("_Heartbeat", (), {}), _validate_child_output_schema=lambda *a, **k: None,
     _fabricated_entry=lambda *a, **k: {}, _signal_child_stop=noop)
stub("agent.subagents.config",
     _get_max_async_children=lambda: 0, _get_prefix_stagger_seconds=lambda: 0.0,
     _get_independent_completions=lambda: False,
     # names spawn.py imports at module level (config.py renames: max_async_children -> max_concurrent_children)
     _get_max_concurrent_children=lambda: 0, _get_max_spawn_depth=lambda: 1,
     _get_oneshot_max_children=lambda: 0, _get_orchestrator_enabled=lambda: False,
     _inherit_parent_capabilities=lambda c: c, _merge_request_overrides=lambda a, b: b,
     _resolve_child_credential_pool=lambda *a, **k: None, _resolve_child_runtime=lambda *a, **k: None,
     _subagent_auto_approve=lambda: False, _subagent_auto_deny=lambda: False)
stub("agent.subagents.progress",
     SUBAGENT_FAILURE_STATUSES=frozenset({"failed", "error", "timeout"}),
     _print_completion_line=noop, _quiet=contextlib.nullcontext,
     describe_subagent_failure=lambda *a, **k: "", format_batch_tag=lambda *a, **k: "",
     # spawn.py:38-42 import surface
     _build_child_progress_callback=lambda *a, **k: noop, _build_child_system_prompt=lambda *a, **k: "",
     _clean_error_text=lambda s: s, _emit_parent_console=noop,
     _resolve_workspace_hint=lambda *a, **k: None, _safe_progress=noop,
     format_subagent_failure_line=lambda *a, **k: "")
stub("agent.subagents.registry", _capture_gateway_steer_authority=lambda s: (None, None))
stub("agent.subagents.results", _finalize_child_results=noop)
# _resolve_async_wake_sid moved out of spawn.py into agent/subagents/batch.py (4ae91d1a13). Capture the real function
# BEFORE batch is stubbed for spawn's benefit -- spawn must keep its controlled collaborators, but the case under test
# needs the live implementation, and reaching for it on the stub returned noop (None) for all 21 cases.
import agent.subagents.batch as _real_batch  # noqa: E402

stub("agent.subagents.batch", _Batch=type("_Batch", (), {}), _announce_batch=noop,
     _capture_origin=lambda *a, **k: None, _run_batch=noop)

FLAGS = {"env": {}, "finite": None, "async_supported": False, "async_raises": False}


def supported():
    if FLAGS["async_raises"]:
        raise RuntimeError("probe")
    return FLAGS["async_supported"]


stub("gateway.session_context",
     get_session_env=lambda k, d="": FLAGS["env"].get(k, d),
     async_delivery_supported=supported,
     session_history_delivery_supported=lambda: False)
stub("gateway.session_finite", finite_turn_required=lambda: FLAGS["finite"])

# spawn.py imports its whole sibling surface at module level, and that surface keeps growing upstream (4ae91d1a13 split
# the runtime across agent/subagents/). Rather than hand-listing ~40 names -- the list above is already one rename out of
# date, which is what made this area grade SILENT -- read spawn.py's own imports and fill anything missing on a module
# that is already stubbed here. Only stubbed modules are touched: the real ones keep their real names.
import ast as _ast
for _node in _ast.walk(_ast.parse(open(QUARRY + "/agent/subagents/spawn.py", encoding="utf-8").read())):
    if isinstance(_node, _ast.ImportFrom) and _node.module and _node.module in sys.modules:
        _m = sys.modules[_node.module]
        for _alias in _node.names:
            if not hasattr(_m, _alias.name):
                setattr(_m, _alias.name, noop)

live = load("agent.subagents.spawn", "agent/subagents/spawn.py")


class _Child:
    def __init__(self, summary):
        self.summary = summary

    def get_activity_summary(self):
        if self.summary is None or (isinstance(self.summary, dict) and self.summary.get("raises")):
            raise RuntimeError("child probe failed")
        return self.summary


def live_out(rec):
    func = rec.get("func")
    if func == "resolve_wake":
        o = rec.get("opts") or {}
        FLAGS["env"] = {"HERMES_SINGLE_QUERY_SESSION": o.get("single_query", "")}
        FLAGS["finite"] = o.get("finite", None)
        FLAGS["async_supported"] = bool(o.get("async_supported", False))
        FLAGS["async_raises"] = bool(o.get("async_raises", False))
        return _real_batch._resolve_async_wake_sid(
            o.get("wake_sid", ""), bool(o.get("history_delivery", False)),
            oneshot_session=bool(o.get("oneshot_session", False)))
    if func == "batch_progress":
        children = [_Child(s) for s in (rec.get("child_agents") or [])]
        parts, in_tool = _real_batch._batch_progress_token(children)
        return {"parts": [list(p) if p is not None else None for p in parts], "in_tool": in_tool}
    if func == "sync_note":
        return _real_batch._SYNC_FALLBACK_NOTES[rec.get("reason")]
    return None


def main():
    cases = mism = 0
    allowed = ("resolve_wake", "batch_progress", "sync_note")
    for line in sys.stdin:
        line = line.strip()
        if not line or "{" not in line:
            continue
        try:
            rec = json.loads(line)
        except ValueError:
            continue
        if rec.get("func") not in allowed:
            continue
        cases += 1
        try:
            py = live_out(rec)
        except Exception as exc:
            py = {"__raise__": type(exc).__name__, "msg": str(exc)}
        got = rec.get("out")
        if py != got:
            mism += 1
            print(f"MISMATCH {G} case={rec.get('case')} C={got!r} PY={py!r}", file=sys.stderr)
    if cases == 0:
        print(f"ORACLE {G}: 0 cases (link failure in disguise)")
        return 1
    print(f"ORACLE {G}: {cases} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
