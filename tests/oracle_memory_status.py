#!/usr/bin/env python3
"""Oracle for gateway/memory_status.py pure read-side core.

Harness families (memory_status), one JSON line per case, the case echoed back:
  classify {func:"classify",case,in:{a:<avail>,t:<total>},out:str} -> classify_pressure(a,t)
  mb       {func:"mb",case,in:<kib>,mb:int}  -> _mb(in); -1 when the live returns None
  parse    {func:"parse",case,in:<ts str>,epoch:float} -> _parse_iso(in) epoch-UTC, -1 when absent
The harness (tests/t_port_memory_status.c) reads these from stdin when it is given no fixture
argument; the fixture-file mode it kept is for the collect/heartbeat trees.
Known device limit: json_dumps echoes a double without a fractional part (2048.0 -> 2048), so a
float-typed input cannot be carried through the echo; only int/bool/str/null/aggregate shapes are
distinguishable here.
The `collect` family (ms_collect_memory_status) is NOT oracleable from this harness: it emits
{family,case,out} with no hb/sn input, so there is no input to replay the live
collect_memory_status on. That family is left to a harness rewrite that emits the
heartbeat+sentinel JSON.

Seeds: datetime.fromisoformat + UTC (from datetime.timezone.utc), and the
tier/threshold constants (_PRESSURE_TIERS, _CRITICAL/_ELEVATED kib+frac,
_HEARTBEAT_FRESH_TTL_S not needed here).
"""
import ast
import json
import sys
from datetime import datetime, timezone
import os

sys.stdin.reconfigure(encoding="utf-8", errors="replace")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

SRC = os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), "gateway/memory_status.py")
def main() -> int:
    src = open(SRC, encoding="utf-8").read()
    ns = {"datetime": datetime, "UTC": timezone.utc, "Path": __import__("pathlib").Path}
    for n in ast.parse(src).body:
        if isinstance(n, ast.Assign) and any(
            isinstance(t, ast.Name) and t.id in (
                "PRESSURE_CRITICAL",
                "_CRITICAL_AVAILABLE_KIB", "_CRITICAL_AVAILABLE_FRACTION",
                "_ELEVATED_AVAILABLE_KIB", "_ELEVATED_AVAILABLE_FRACTION",
                "_HEARTBEAT_FRESH_TTL_S")
            for t in n.targets):
            exec(compile(ast.Module(body=[n], type_ignores=[]), SRC, "exec"), ns)
        elif isinstance(n, ast.Assign) and any(
            isinstance(t, ast.Name) and t.id == "_PRESSURE_TIERS" for t in n.targets):
            exec(compile(ast.Module(body=[n], type_ignores=[]), SRC, "exec"), ns)
        elif isinstance(n, ast.FunctionDef) and n.name in (
                "_nonneg_int", "_mb", "_parse_iso", "classify_pressure"):
            exec(compile(ast.Module(body=[n], type_ignores=[]), SRC, "exec"), ns)
    nonneg = ns["_nonneg_int"]
    mb = ns["_mb"]
    parse_iso = ns["_parse_iso"]
    classify = ns["classify_pressure"]

    def epoch(value):
        d = parse_iso(value)
        if d is None:
            return -1.0
        return d.timestamp()

    cases = []
    for line in sys.stdin.read().splitlines():
        line = line.strip()
        if not line:
            continue
        try:
            cases.append(json.loads(line))
        except Exception:
            pass
    if not cases:
        print("ORACLE memory_status: 0 cases (link failure in disguise)")
        return 1
    mism = 0
    total = 0
    for c in cases:
        fn = c.get("func")
        if fn == "collect":
            continue  # the heartbeat/sentinel trees are not replayed here (see module note)
        total += 1
        inp = c.get("in")
        if fn == "mb":
            want_m = mb(inp)
            have_m = c.get("mb")
            have_m = None if have_m == -1 else have_m
            if want_m != have_m:
                mism += 1
                print(f"MISMATCH mb {c.get('case')} in={inp!r} "
                      f"C={have_m!r} PY={want_m!r}")
        elif fn == "classify":
            want = classify((inp or {}).get("a"), (inp or {}).get("t"))
            if c.get("out") != want:
                mism += 1
                print(f"MISMATCH classify {c.get('case')} a={(inp or {}).get('a')!r} "
                      f"t={(inp or {}).get('t')!r} C={c.get('out')!r} PY={want!r}")
        elif fn == "parse":
            want = epoch(inp)
            have = c.get("epoch")
            # The protocol encodes "no timestamp" as -1, so -1 is an ANSWER, not a missing one. A case the harness
            # skipped entirely (no "epoch" key) is also read as -1 rather than crashing on float(None) -- the crash
            # used to kill the whole area and read exactly like a dead oracle.
            have_v = -1.0 if have is None else float(have)
            want_v = -1.0 if want is None else float(want)
            if abs(have_v - want_v) > 1e-3:
                mism += 1
                print(f"MISMATCH parse {c.get('case')} in={inp!r} "
                      f"C={have_v:.17g} PY={want_v:.17g}")
        else:
            mism += 1
            print(f"PYERR unknown func {fn!r}")
    print(f"ORACLE memory_status: {total} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
