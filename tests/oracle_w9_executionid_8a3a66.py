#!/usr/bin/env python3
"""Differential oracle for gate w9_executionid_8a3a66 (cron/execution_identity.py).

The LIVE enter_cron_execution / current_cron_execution defs are AST-extracted from
the quarry and executed in a registered module namespace with stubbed collaborators
(ContextVar, CronExecution dataclass, current_profile_name, delegation context). The
C port's *_ex seams expose exactly the deterministic identity-building logic those
functions perform. Both sides are fed the same fixture; 'out' is compared.
"""
import __future__
import ast
import builtins
import json
import sys
import types
from pathlib import Path

try:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    if hasattr(sys.stdin, "reconfigure"):
        sys.stdin.reconfigure(encoding="utf-8", errors="replace")
except (ValueError, OSError):
    pass

_HERE = Path(__file__).resolve()
QUARRY = _HERE.parents[2] / "hermes-agent"
if not (QUARRY / "cron" / "execution_identity.py").is_file():
    QUARRY = Path.home() / "hermes-agent"
sys.path.insert(0, str(QUARRY))
SRC = str(QUARRY / "cron/execution_identity.py")
NAME = "w9_executionid_8a3a66"
# _current_bound is a private helper of the SAME module that current_cron_execution calls (execution_identity.py:60-64):
# without it every current case dies NameError, which a fail-soft projection would read as "no identity".
PORTED = ["enter_cron_execution", "exit_cron_execution", "current_cron_execution", "_current_bound"]

_TREE = ast.parse(Path(SRC).read_text(encoding="utf-8"))
_FLAGS = __future__.annotations.compiler_flag
_CODE = {}
for _n in _TREE.body:
    if isinstance(_n, ast.FunctionDef) and _n.name in PORTED:
        _CODE[_n.name] = compile(
            ast.Module(body=[_n], type_ignores=[]), SRC, "exec",
            flags=_FLAGS, dont_inherit=True)
_missing = set(PORTED) - set(_CODE)
if _missing:
    print(f"ORACLE {NAME}: FATAL missing live defs: {sorted(_missing)}", file=sys.stderr)
    sys.exit(1)

_MOD = types.ModuleType("w9ei_live_execution_identity")
_MOD.__dict__.update({"__name__": "w9ei_live_execution_identity", "__builtins__": builtins})
sys.modules["w9ei_live_execution_identity"] = _MOD
_NS = _MOD.__dict__
for _nm in PORTED:
    exec(_CODE[_nm], _NS)


# The live defs do lazy `from hermes_cli.profiles import current_profile_name`
# and `from agent.delegation_context import is_delegated_child_context`. Register
# stubs for both (with parent-package bootstrap) and refill their attrs per case.
def _pkg(name):
    m = types.ModuleType(name)
    m.__path__ = []
    sys.modules[name] = m
    return m


_AGENT = _pkg("agent")
_HC = _pkg("hermes_cli")
_PROFILES = types.ModuleType("hermes_cli.profiles")
_DELEG = types.ModuleType("agent.delegation_context")
_SCHED_DELIVERY = types.ModuleType("cron.scheduler_delivery")
_SCHED_DELIVERY._snapshot_delivery_job = lambda job: {}
_PROFILES.current_profile_name = lambda default=None: "default"
_DELEG.is_delegated_child_context = lambda: False
# `from agent.delegation_context import enter_non_dispatcher_owned_context` (delegation_context.py:48) is imported in the
# same statement inside enter_cron_execution: a stub without it raised ImportError and every enter case died before the
# body ran. It returns a Token used by the matching restore.
_DELEG.enter_non_dispatcher_owned_context = lambda: "deleg-token"
_DELEG.exit_non_dispatcher_owned_context = lambda token=None: None
# Every public name of agent/delegation_context.py (README of the stub: keep them all -- the reference imports these
# inside functions, so a missing one surfaces as ImportError only on the branch that uses it).
_DELEG.non_dispatcher_owned_context = lambda: __import__("contextlib").nullcontext()
_DELEG.delegated_child_context = lambda session_id=None: __import__("contextlib").nullcontext()
_DELEG.is_dispatcher_owned_worker_context = lambda: False
_DELEG.explicit_board_intent_is_pinned = lambda: False
_DELEG.owned_kanban_task = lambda: ""
_DELEG.is_delegated_child_process_context = lambda: False
_DELEG.scrub_kanban_env = lambda env=None: dict(env or {})
_DELEG.kanban_path_is_fenced = lambda path=None: False
_CRON = _pkg("cron")
_CRON.scheduler_delivery = _SCHED_DELIVERY
sys.modules["cron.scheduler_delivery"] = _SCHED_DELIVERY
sys.modules["hermes_cli.profiles"] = _PROFILES
sys.modules["agent.delegation_context"] = _DELEG
_HC.profiles = _PROFILES
_AGENT.delegation_context = _DELEG


# cron/execution_identity.py:17-37 defines CronExecution and _BoundCronExecution as module-level dataclasses. The oracle
# execs only function nodes, so both were unbound: enter_cron_execution died with
# NameError("name '_BoundCronExecution' is not defined") before the ContextVar was ever set.
import dataclasses as _dc


@_dc.dataclass(frozen=True)
class CronExecution:
    job_id: str
    job_name: str
    execution_id: str
    source: str
    scheduled_instant: object
    started_at: object
    profile: str


@_dc.dataclass(frozen=True)
class _BoundCronExecution:
    execution: CronExecution
    delivery_job: dict


_NS["CronExecution"] = CronExecution
_NS["_BoundCronExecution"] = _BoundCronExecution
class _Token:
    pass


class _CtxVar:
    def __init__(self):
        self.value = None

    def set(self, value):
        old = self.value
        self.value = value
        _Token.old = old
        return _Token()

    def get(self):
        return self.value

    def reset(self, token):
        self.value = _Token.old


_NS["_CURRENT"] = _CtxVar()
_NS["CronExecution"] = lambda **kw: types.SimpleNamespace(**kw)


def norm(v):
    if _dc.is_dataclass(v) and not isinstance(v, type):
        return {f.name: norm(getattr(v, f.name)) for f in _dc.fields(v)}
    if isinstance(v, types.SimpleNamespace):
        return {k: norm(x) for k, x in vars(v).items() if not callable(x)}
    if isinstance(v, dict):
        return {k: norm(x) for k, x in v.items()}
    if isinstance(v, (list, tuple)):
        return [norm(x) for x in v]
    return v


def drive(rec):
    inp = rec["in"]
    func = rec["func"]
    if func == "enter":
        _PROFILES.current_profile_name = lambda default=None: (inp.get("profile") or default)
        _NS["enter_cron_execution"](
            inp.get("job") or {}, inp.get("execution_id", ""),
            inp.get("record") or {})
        # `current_cron_execution()` returns bound.execution, not the wrapper (execution_identity.py:69-71); the wrapper
        # also carries the delivery snapshot, which is a different seam (_current_cron_execution_job).
        bound = _NS["_CURRENT"].get()
        return norm(bound.execution) if bound is not None else None
    if func == "current":
        bound = inp.get("bound")
        # The ContextVar holds a _BoundCronExecution, not a bare CronExecution (execution_identity.py:29-37,55):
        # seeding the wrapper's fields directly left `bound.execution` undefined for every current case.
        # Partial seeds ({"job_id","profile"}) are legal in the fixture: with delegated=true the wrapper is never read,
        # and filling the absent fields keeps the construction total instead of raising TypeError on a case whose
        # meaning is "no identity in a delegated child".
        _NS["_CURRENT"].value = (
            _BoundCronExecution(
                CronExecution(**{**{f.name: None for f in _dc.fields(CronExecution)}, **bound}), {})
            if isinstance(bound, dict) else None)
        _DELEG.is_delegated_child_context = lambda: bool(inp.get("delegated", False))
        return norm(_NS["current_cron_execution"]())
    raise KeyError(func)


def main():
    n = mism = shown = 0
    for line in sys.stdin:
        line = line.strip()
        if not line:
            continue
        rec = json.loads(line)
        n += 1
        try:
            out = drive(rec)
        except BaseException as e:
            out = {"__raise__": type(e).__name__}
        got = rec.get("out")
        if got != out:
            mism += 1
            if shown < 10:
                shown += 1
                print(f"MISMATCH {rec.get('func')} case {n}:")
                ct = (got or {}).get("trace") if isinstance(got, dict) else None
                pt = (out or {}).get("trace") if isinstance(out, dict) else None
                if isinstance(ct, list) and isinstance(pt, list):
                    for k in range(max(len(ct), len(pt))):
                        a_ = ct[k] if k < len(ct) else None
                        b_ = pt[k] if k < len(pt) else None
                        if a_ != b_:
                            print(f"  trace diverges at [{k}] (C n={len(ct)}, PY n={len(pt)})")
                            print(f"    C  ={json.dumps(a_, ensure_ascii=False)[:400]}")
                            print(f"    PY ={json.dumps(b_, ensure_ascii=False)[:400]}")
                            break
                print(f"  C={json.dumps(got, ensure_ascii=False)[:800]}")
                print(f"  P={json.dumps(out, ensure_ascii=False)[:800]}")
    print(f"ORACLE {NAME}: {n} cases, {mism} mismatches")
    sys.exit(1 if (mism or n == 0) else 0)


if __name__ == "__main__":
    main()
