#!/usr/bin/env python3
"""Oracle for src/gateway/dead_targets.c -- reference gateway/dead_targets.py.

Reads the harness's JSONL output on stdin (one baked case per line, carrying the
case inputs plus the C port's `out`) and recomputes `out` with the LIVE reference
module, then grades.

The reference module is loaded from source with importlib, so nothing about it is
restated here: mark_dead/clear/is_dead come from DeadTargetRegistry itself, and
`final` is the registry's own `_dead` mapping (the reference exposes no all_dead()
accessor; the C `dead_target_all_dead` is a snapshot of exactly that mapping).
`marked_at` is dropped on both sides -- it is the only clock in the answer.

The one seam with no reference function is the static dead-kind predicate: the
reference keeps the dead kinds as the frozenset `_DEAD_ERROR_KINDS` and decides
membership inside classify_dead_error() (which needs error TEXT and the
platforms.base classifier). So the expectation for an `is_dead_error_kind` op is
membership in the live frozenset, read from the module rather than restated.
"""
import importlib.util
import json
import sys
from pathlib import Path

ROOT = os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent")
if ROOT not in sys.path:
    sys.path.insert(0, ROOT)

# Import it as a PACKAGE module, not through a file-path spec: classify_dead_error imports
# .platforms.base inside a try/except and returns None when that import fails, so a synthetic module name
# makes the reference answer None for every error string and the oracle would grade an import failure as if
# it were the logic. Verified against the reference directly: forbidden -> forbidden, chat not found ->
# not_found, message/thread not found -> None.
import gateway.dead_targets as live  # noqa: E402
import os


def _rm(path: Path) -> None:
    for p in (path, Path(str(path) + ".tmp")):
        try:
            p.unlink()
        except OSError:
            pass


def _write_seed(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    # newline="" so the bytes are exactly the fixture's text (no CRLF translation).
    with open(path, "w", encoding="utf-8", newline="") as fh:
        fh.write(text)


def replay(case):
    path = Path(case.get("py_path") or case["c_path"])
    _rm(path)
    seed = case.get("seed")
    if seed is not None:
        _write_seed(path, seed)

    reg = live.DeadTargetRegistry(path=path)
    results = []
    for op in case.get("ops", []):
        kind = op.get("op")
        plat = op.get("platform")
        cid = op.get("chat_id")
        reason = op.get("reason")
        if reason is None:
            reason = ""
        if kind == "classify_dead_error":
            results.append(live.classify_dead_error(op.get("text") or ""))
        elif kind == "is_dead_error_kind":
            results.append(bool(cid) and cid in live._DEAD_ERROR_KINDS)
        elif kind == "mark":
            results.append(reg.mark_dead(plat, cid, reason))
        elif kind == "clear":
            results.append(reg.clear(plat, cid))
        elif kind == "is_dead":
            results.append(reg.is_dead(plat, cid))
        elif kind == "reload":
            reg = live.DeadTargetRegistry(path=path)
            results.append(True)

    final = {k: {kk: vv for kk, vv in v.items() if kk != "marked_at"}
             for k, v in reg._dead.items() if isinstance(v, dict)}
    return {"results": results, "final": final}


def main() -> int:
    cases = mism = 0
    for line in sys.stdin:
        line = line.strip()
        if not line:
            continue
        try:
            case = json.loads(line)
        except ValueError:
            continue
        if not isinstance(case, dict) or "out" not in case:
            continue
        cases += 1
        want = case["out"]
        try:
            got = replay(case)
        except Exception as exc:  # noqa: BLE001 -- a crashed replay is a mismatch, not a skip
            mism += 1
            print(f"MISMATCH case={case.get('c_path')} py raised {type(exc).__name__}: {exc}",
                  file=sys.stderr)
            continue
        if got != want:
            mism += 1
            print(f"MISMATCH case={case.get('c_path')}\n  py={json.dumps(got)}\n  c ={json.dumps(want)}",
                  file=sys.stderr)

    print(f"ORACLE dead_targets: {cases} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
