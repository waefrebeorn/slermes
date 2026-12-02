#!/usr/bin/env python3
"""oracle_plugin_guard.py — the live-reference twin of src/tools/plugin_guard.c
(itself a port of tools/plugin_guard.py, which forwards to
hermes_cli.plugins_install_scan).

Contract
    stdin : the harness's JSONL, one object per op (tests/bake_all_oracles.py
            pipes the harness output here).
    no stdin : replay tests/fixtures/plugin_guard.jsonl's ops and grade the
            expectation each line RECORDS in ``out`` against the live
            reference, so a recorded expectation can never outlive the code it
            was derived from.

Only stable facts are compared: verdict, trust_level, summary, the finding set
(pattern_id, severity, category, file, line, match, description),
allowed_null_forced, reason, force_allowed. ``scanned_at`` is wall-clock and is
never in the envelope; paths are normalised to POSIX because the reference
renders POSIX while a Windows caller can hand the port backslashes.

Plugin dirs resolve against $ORACLE_FIXDIR exactly as tests/t_port_plugin_guard.c
does (default "."), so the two sides always expand the same path.
"""
from __future__ import annotations

import json
import os
import sys
from collections import Counter
from pathlib import Path

HERE = Path(__file__).resolve().parent
REF_ROOT = os.environ.get("SLERMES_REF_ROOT", "C:/Users/eman5/hermes-agent")
sys.path.insert(0, REF_ROOT)
from tools.plugin_guard import scan_plugin, should_allow_plugin_install  # noqa: E402

FIXTURE = HERE / "fixtures" / "plugin_guard.jsonl"
BASE = Path(os.environ.get("ORACLE_FIXDIR") or ".")
FKEYS = ("pattern_id", "severity", "category", "file", "line", "match", "description")
REPORT_KEYS = ("verdict", "trust_level", "summary")

_missing_dirs: list[str] = []


def finding_dict(f) -> dict:
    return {
        "pattern_id": f.pattern_id,
        "severity": f.severity,
        "category": f.category,
        # Path rendering differs by platform; the reference emits POSIX.
        "file": str(f.file).replace("\\", "/"),
        "line": f.line,
        "match": f.match,
        "description": f.description,
    }


def expectation(op: dict) -> dict:
    """What the live reference says this op must produce."""
    d = BASE / op.get("dir", "")
    if not d.is_dir():
        _missing_dirs.append(str(d))
    result = scan_plugin(d, source=op.get("source", ""))
    allowed, reason = should_allow_plugin_install(result, force=False)
    forced, _ = should_allow_plugin_install(result, force=True)
    return {
        "verdict": result.verdict,
        "trust_level": result.trust_level,
        "summary": result.summary,
        "findings": [finding_dict(f) for f in result.findings],
        "allowed_null_forced": "None" if allowed is None else ("True" if allowed else "False"),
        "reason": reason,
        "force_allowed": bool(forced),
    }


def fkey(f: dict) -> tuple:
    return tuple(int(f.get(k) or 0) if k == "line" else str(f.get(k, "")) for k in FKEYS)


def fmt_finding(k: tuple) -> str:
    pattern_id, severity, category, file, line, match, _desc = k
    return f"{pattern_id}/{severity}/{category} {file}:{line} {match[:60]!r}"


def diff_case(label: str, got: dict, want: dict) -> list[str]:
    out = []
    for k in REPORT_KEYS + ("allowed_null_forced", "reason", "force_allowed"):
        if got.get(k) != want[k]:
            out.append(f"MISMATCH {label} {k}: got {got.get(k)!r} want {want[k]!r}")
    have = Counter(fkey(f) for f in (got.get("findings") or []))
    need = Counter(fkey(f) for f in want["findings"])
    for k in sorted(need - have, key=str):
        out.append(f"MISMATCH {label} finding MISSING (reference has it): {fmt_finding(k)}")
    for k in sorted(have - need, key=str):
        out.append(f"MISMATCH {label} finding EXTRA (port invents it): {fmt_finding(k)}")
    return out


def fixture_ops() -> list[dict]:
    if not FIXTURE.is_file():
        return []
    ops = []
    for line in FIXTURE.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if line:
            ops.append(json.loads(line))
    return ops


def main() -> int:
    payload = sys.stdin.read() if not sys.stdin.isatty() else ""
    mode = "harness"
    if payload.strip():
        lines = [json.loads(l) for l in payload.splitlines() if l.strip()]
    else:
        mode = "replay"
        lines = fixture_ops()

    if not lines:
        print("ORACLE plugin_guard: 0 cases, 0 mismatches [no harness output on stdin "
              "and no fixture ops; nothing was measured]", file=sys.stderr)
        return 2

    bad: list[str] = []
    n = 0
    for i, line in enumerate(lines, 1):
        n += 1
        op = {k: line.get(k, "") for k in ("kind", "dir", "name", "source")}
        want = expectation(op)
        label = f"[{i}] {op['dir'] or '<no dir>'}"
        got = line if mode == "harness" else line.get("out")
        if got is None:
            bad.append(f"MISMATCH {label} has no recorded expectation (out) to grade against")
            continue
        bad.extend(diff_case(label, got, want))

    if mode == "harness":
        ops_in_fixture = len(fixture_ops())
        if ops_in_fixture and n != ops_in_fixture:
            bad.append(f"MISMATCH case count: harness emitted {n}, fixture asks {ops_in_fixture}")

    for m in bad:
        print(m)
    if _missing_dirs:
        print(f"ORACLE plugin_guard: {n} cases, {len(bad)} mismatches — FIXTURE DIRS NOT FOUND "
              f"({_missing_dirs[0]}); run from the repo root with ORACLE_FIXDIR unset")
        return 1
    suffix = " (replay: fixture expectations vs reference; no harness output on stdin)" if mode == "replay" else ""
    print(f"ORACLE plugin_guard: {n} cases, {len(bad)} mismatches{suffix}")
    return 0 if not bad else 1


if __name__ == "__main__":
    raise SystemExit(main())
