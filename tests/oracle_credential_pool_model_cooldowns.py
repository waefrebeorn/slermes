#!/usr/bin/env python3
"""Differential oracle for agent/credential_pool_model_cooldowns.py -- the
first-429 rotation decision (area credential_pool_model_cooldowns).

Drives the LIVE defs: the AST of account_window_spent, usage_allowance_spent,
_reset_outlasts_live_wait, _idle_sibling, first_429_rotates and the
model_cooldown_until they lean on (:49-120) is exec'd into ONE namespace together
with their module constants (:27-30), the LIVE _parse_absolute_timestamp
(agent/credential_pool_timestamps.py:9) and LIVE_RETRY_WAIT_CAP_S
(agent/retry_utils.py:179). Nothing is restated here: the compared values are the
reference module's own answers.

Seams, scripted per case from in.*:
  - time.time()  -> in.now  (one frozen reading per case; upstream reads it once
                   in _reset_outlasts_live_wait and once per model_cooldown_until,
                   which coincide on a frozen clock)
  - pool.entries -> in.io.pool.entries, counted (the C harness reports the same
                   count as out.pool_entries_calls, so the SHORT-CIRCUIT -- a
                   sole credential never paying for the pool read -- is measured,
                   not assumed)
  - STATUS_DEAD / STATUS_EXHAUSTED / failed's attributes are the LIVE objects:
    agent.credential_pool is imported for real, entry doubles are attribute
    namespaces (the live code reads entry.model_cooldowns).

Compares out.ret and out.pool_entries_calls. Fail-closed: a case with no out is a
mismatch. Summary line goes to stderr (and stdout, for the baker's tail).
"""
import __future__
import ast
import datetime as _datetime
import json
import sys
import types
from pathlib import Path
import os

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    sys.stdin.reconfigure(encoding="utf-8", errors="replace")

QUARRY = Path(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))
MOD = QUARRY / "agent" / "credential_pool_model_cooldowns.py"
TS = QUARRY / "agent" / "credential_pool_timestamps.py"
RU = QUARRY / "agent" / "retry_utils.py"
NAME = "credential_pool_model_cooldowns"

if str(QUARRY) not in sys.path:
    sys.path.insert(0, str(QUARRY))

FUNCS = ["account_window_spent", "usage_allowance_spent", "_reset_outlasts_live_wait",
         "_idle_sibling", "first_429_rotates", "model_cooldown_until"]
CONSTS = ["ACCOUNT_WIDE_PLAN_WINDOWS", "_USAGE_LIMIT_REASON_TOKENS",
          "_USAGE_LIMIT_MESSAGE_TOKENS"]
EXTRA_FUNCS = ["_parse_absolute_timestamp"]
EXTRA_CONSTS = ["LIVE_RETRY_WAIT_CAP_S"]

_FLAGS = __future__.annotations.compiler_flag


def _wanted(tree, funcs, consts):
    out = {}
    for node in tree.body:
        if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef)) and node.name in funcs:
            out[node.name] = node
        elif isinstance(node, ast.Assign):
            for tgt in node.targets:
                if isinstance(tgt, ast.Name) and tgt.id in consts:
                    out[tgt.id] = node
    return out


def _code(node, src):
    return compile(ast.Module(body=[node], type_ignores=[]), src, "exec",
                   flags=_FLAGS, dont_inherit=True)


for path, funcs, consts in ((MOD, FUNCS, CONSTS), (TS, EXTRA_FUNCS, []),
                            (RU, [], EXTRA_CONSTS)):
    if not path.is_file():
        print(f"{NAME}: missing reference {path}", file=sys.stderr)
        sys.exit(2)

NODES = {}
for path, funcs, consts in ((MOD, FUNCS, CONSTS), (TS, EXTRA_FUNCS, []),
                            (RU, [], EXTRA_CONSTS)):
    text = path.read_text(encoding="utf-8")
    for name, node in _wanted(ast.parse(text), funcs, consts).items():
        NODES[name] = (node, str(path))
missing = [n for n in FUNCS + CONSTS + EXTRA_FUNCS + EXTRA_CONSTS if n not in NODES]
if missing:
    print(f"{NAME}: live defs/constants NOT FOUND upstream: {missing}", file=sys.stderr)
    sys.exit(2)


class Clock:
    """time.time() seam: a frozen reading per case."""

    def __init__(self, now):
        self.now = now

    def time(self):
        return self.now


def build_ns(now):
    ns = {"__name__": NAME + "_live", "time": Clock(now),
          # _parse_absolute_timestamp's ISO branch calls datetime.fromisoformat
          "datetime": _datetime.datetime}
    for name, (node, src) in NODES.items():
        exec(_code(node, src), ns)
    return ns


def _obj(value):
    """JSON dict -> attribute namespace (entries/failed are PooledCredentials)."""
    if value is None:
        return None
    if isinstance(value, dict):
        return types.SimpleNamespace(**value)
    return value


def drive(rec, ns, calls):
    inp = rec.get("in") or {}
    func = rec["func"]
    ec = inp.get("error_context")
    now = inp.get("now", 0.0)
    model = inp.get("model")
    failed = _obj(inp.get("failed"))
    entries = (inp.get("io") or {}).get("pool.entries")

    def pool_entries():
        calls["n"] += 1
        return [_obj(e) for e in (entries or [])]

    pool = types.SimpleNamespace(entries=pool_entries)
    if func == "account_window_spent":
        return ns[func](ec)
    if func == "usage_allowance_spent":
        return ns[func](ec)
    if func == "_reset_outlasts_live_wait":
        return ns[func](ec)
    if func == "_idle_sibling":
        return ns[func](pool, failed, model)
    if func == "first_429_rotates":
        return ns[func](ec, pool, failed, model)
    raise KeyError(func)


def main():
    cases = mism = 0
    for line in sys.stdin:
        line = line.strip()
        if not line:
            continue
        try:
            rec = json.loads(line)
        except ValueError:
            continue
        if rec.get("func") not in ("account_window_spent", "usage_allowance_spent",
                                   "_reset_outlasts_live_wait", "_idle_sibling",
                                   "first_429_rotates"):
            continue
        cases += 1
        calls = {"n": 0}
        now = (rec.get("in") or {}).get("now", 0.0)
        try:
            ns = build_ns(now)
            ret = drive(rec, ns, calls)
        except BaseException as exc:  # noqa: BLE001 - reported, never swallowed
            mism += 1
            print(f"MISMATCH {NAME} {rec.get('func')} case={rec.get('case')}: live raised {exc!r}",
                  file=sys.stderr)
            continue
        py = {"ret": bool(ret), "pool_entries_calls": calls["n"]}
        got = rec.get("out")
        if py != got:
            mism += 1
            print(f"MISMATCH {NAME} {rec.get('func')} case={rec.get('case')} py={py!r} c={got!r}",
                  file=sys.stderr)
    msg = f"ORACLE {NAME}: {cases} cases, {mism} mismatches"
    print(msg, file=sys.stderr)
    print(msg)
    sys.exit(1 if mism else 0)


if __name__ == "__main__":
    main()
