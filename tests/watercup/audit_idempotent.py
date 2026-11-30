#!/usr/bin/env python3
"""audit_idempotent.py -- can a harness read back the record it just wrote?

bake overwrites every fixture with the harness's OWN output. The next bake then feeds that output back in, and the sweep
feeds recorded bodies back through the harness on every run. A harness that emits `{"in": {...}, "out": N}` but reads
only top-level fields silently gets its arguments as "" the second time -- it still prints a record, still has an `out`,
and still grades green against an oracle that reconstructs its inputs the same broken way.

cache_point_allowed was exactly that: eight cases, every one of them calling the port with model_id="" and placement=""
while the fixture appeared to carry eight distinct model ids. It only surfaced because the recorder's new answer check
noticed the record carried nothing but its own echo.

So: run each area's recorded output back through its harness and compare the answers. Same answer = the record is a real
input. Different answer = the harness cannot read what it wrote, and every fixture for that area is suspect.

    audit_idempotent.py [--jobs N] [--limit N] [--show N]
"""
from __future__ import annotations

import json
import os
import sys
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ledger  # noqa: E402  -- only for _sandbox_env: 23 areas exit 2 without their own HOME

REPO = r"C:\Users\eman5\slermes"
BIN = os.path.join(REPO, ".testbin", "bake_all")
EXP = os.path.join(REPO, ".testbin", "expected")

ECHO = ("func", "fn", "function", "method", "case", "tag", "family", "op", "action", "in")


def answer_of(d: dict):
    """Every key that is not the selector and not a copy of the input."""
    known = set(ECHO)
    for container in ("in", "args", "kw", "seams"):
        if isinstance(d.get(container), dict):
            known |= set(d[container].keys())
    return {k: v for k, v in d.items() if k not in known}


def body_of(area: str) -> bytes | None:
    path = os.path.join(EXP, area + ".expected")
    try:
        raw = open(path, "rb").read()
    except OSError:
        return None
    # The expectation file is a small header (sig=/oracle=/fixture=/rc=) followed by graded=/--stdout-- and THEN the
    # harness output. Feeding the header back made 44 harnesses exit 1 with no rows and looked like 44 broken areas.
    marker = raw.find(b"--stdout--")
    if marker >= 0:
        body = raw[marker + len(b"--stdout--"):]
    else:
        i = raw.find(b"\nrc=")
        body = raw[raw.find(b"\n", i + 1) + 1:] if i >= 0 else b""
    return body.strip() and body or None


def rows_of(blob: bytes) -> list[dict]:
    out = []
    for ln in blob.decode("utf-8", "replace").replace("\r", "").split("\n"):
        ln = ln.strip()
        if not ln.startswith("{"):
            continue
        try:
            d = json.loads(ln)
        except ValueError:
            continue
        if isinstance(d, dict):
            out.append(d)
    return out


def check(area: str):
    exe = os.path.join(BIN, area + ".exe")
    if not (os.path.isfile(exe) and os.path.isfile(os.path.join(EXP, area + ".expected"))):
        return None
    body = body_of(area)
    if not body:
        return None
    first = rows_of(body)
    if not first:
        return None
    import subprocess
    # An area whose oracle guards HOME == SLERMES_HOME exits with no output when run bare, which reads as "row count
    # 0 -> 0" and buries the real answers-differ cases under forty sandbox artefacts.
    env = ledger._sandbox_env(area)
    r = subprocess.run([exe], input=body, capture_output=True, timeout=600, env=env or dict(os.environ))
    second = rows_of(r.stdout)
    if len(second) != len(first):
        return {"area": area, "kind": "row count", "n": len(first), "m": len(second)}
    differ = []
    for a, b in zip(first, second):
        if answer_of(a) != answer_of(b):
            differ.append((answer_of(a), answer_of(b), a))
    if differ:
        return {"area": area, "kind": "answers differ", "n": len(first), "differ": len(differ),
                "sample": differ[0]}
    return {"area": area, "kind": "ok", "n": len(first)}


def main() -> int:
    args = sys.argv[1:]
    jobs, show, limit = 6, 8, 0
    for i, a in enumerate(args):
        if a == "--jobs" and i + 1 < len(args):
            jobs = int(args[i + 1])
        if a == "--show" and i + 1 < len(args):
            show = int(args[i + 1])
        if a == "--limit" and i + 1 < len(args):
            limit = int(args[i + 1])
    areas = sorted(x[:-9] for x in os.listdir(EXP) if x.endswith(".expected"))
    if limit:
        areas = areas[:limit]
    bad, ok, skipped = [], 0, 0
    with ThreadPoolExecutor(max_workers=jobs) as pool:
        for res in pool.map(check, areas):
            if res is None:
                skipped += 1
                continue
            if res["kind"] == "ok":
                ok += 1
            else:
                bad.append(res)
    bad.sort(key=lambda r: -r["n"])
    for r in bad[:show]:
        if r["kind"] == "answers differ":
            want, got, rec = r["sample"]
            print(f"{r['area']:44s} {r['differ']}/{r['n']} rows change")
            print(f"    recorded answer {json.dumps(want)[:120]}")
            print(f"    refed answer    {json.dumps(got)[:120]}")
            print(f"    from record     {json.dumps(rec)[:150]}")
        else:
            print(f"{r['area']:44s} row count {r['n']} -> {r['m']}")
    print(f"\n{ok} idempotent, {len(bad)} NOT, {skipped} skipped of {len(areas)} area(s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
