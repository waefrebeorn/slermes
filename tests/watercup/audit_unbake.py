#!/usr/bin/env python3
"""audit_unbake.py -- which harnesses only work because bake already fed them their own output?

bake rewrites every fixture with the harness's own output, `{"fn":...,"in":{...},"out":N}`. A harness that reads its
arguments at the TOP LEVEL then sees nothing: fn="" and every argument defaulted. It still prints a record, still has an
answer, and the oracle -- which rebuilds its inputs the same way -- agrees. cron_delivery_preds sat like that with
nineteen rows that made two distinctions.

The test is direct: take the recorded body, lift each `in` object to the top level (the shape the harness was written
for), run the harness on it, and compare the answers with the recorded ones.

  same answer  -> the harness reads its input wherever it lives, or ignores it in both shapes.
  different    -> the recorded answer came from a defaulted call. The fixture looks like N cases and is really one.

    audit_unbake.py [--jobs N] [--show N]
"""
from __future__ import annotations

import json
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ledger  # noqa: E402

REPO = r"C:\Users\eman5\slermes"
BIN = os.path.join(REPO, ".testbin", "bake_all")
EXP = os.path.join(REPO, ".testbin", "expected")
ANS = ("out", "ret", "result", "answer", "digest", "returned")


def body_of(area: str):
    try:
        raw = open(os.path.join(EXP, area + ".expected"), "rb").read()
    except OSError:
        return None
    m = raw.find(b"--stdout--")
    return raw[m + len(b"--stdout--"):] if m >= 0 else None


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


def answers(rows: list[dict]) -> list[str]:
    return [json.dumps({k: v for k, v in d.items() if k in ANS}, sort_keys=True) for d in rows]


def unbaked(d: dict) -> dict:
    """The same record with `in` lifted to the top level -- what the harness was written to read."""
    inner = d.get("in")
    if not isinstance(inner, dict):
        return d
    out = {k: v for k, v in d.items() if k not in ANS and k != "in"}
    for k, v in inner.items():
        out.setdefault(k, v)
    return out


def check(area: str):
    exe = os.path.join(BIN, area + ".exe")
    if not os.path.isfile(exe):
        return None
    body = body_of(area)
    if not body:
        return None
    rec = rows_of(body)
    if len(rec) < 2 or not any(isinstance(d.get("in"), dict) for d in rec):
        return None
    want = answers(rec)
    payload = ("\n".join(json.dumps(unbaked(d)) for d in rec) + "\n").encode()
    env = ledger._sandbox_env(area)
    try:
        # 60 s, not 600: a harness given an unexpected shape can block on input forever (gateway_revive did), and one
        # such area must not take the whole audit down with a TimeoutExpired.
        r = subprocess.run([exe], input=payload, capture_output=True, timeout=60,
                           env=env or dict(os.environ))
    except subprocess.TimeoutExpired:
        return {"area": area, "kind": "hang", "n": len(rec)}
    got = answers(rows_of(r.stdout))
    if len(got) != len(want):
        return {"area": area, "kind": "row count", "n": len(want), "m": len(got)}
    diff = sum(1 for a, b in zip(want, got) if a != b)
    if not diff:
        return {"area": area, "kind": "ok", "n": len(want)}
    distinct_want = len(set(want))
    distinct_got = len(set(got))
    return {"area": area, "kind": "unbaked", "n": len(want), "diff": diff,
            "want_distinct": distinct_want, "got_distinct": distinct_got,
            "sample": next(([a, b] for a, b in zip(want, got) if a != b), None)}


def main() -> int:
    args = sys.argv[1:]
    jobs, show = 6, 10
    for i, a in enumerate(args):
        if a == "--jobs" and i + 1 < len(args):
            jobs = int(args[i + 1])
        if a == "--show" and i + 1 < len(args):
            show = int(args[i + 1])
    areas = sorted(x[:-9] for x in os.listdir(EXP) if x.endswith(".expected"))
    bad, ok, skipped = [], 0, 0
    with ThreadPoolExecutor(max_workers=jobs) as pool:
        for res in pool.map(check, areas):
            if res is None:
                skipped += 1
            elif res["kind"] == "ok":
                ok += 1
            else:
                bad.append(res)
    bad.sort(key=lambda r: -r.get("diff", 0))
    for r in bad[:show]:
        if r["kind"] == "unbaked":
            print(f"{r['area']:44s} {r['diff']}/{r['n']} answers change when `in` is lifted "
                  f"({r['want_distinct']} distinct recorded -> {r['got_distinct']})")
            if r.get("sample"):
                print(f"    recorded {r['sample'][0][:80]}")
                print(f"    unbaked  {r['sample'][1][:80]}")
        else:
            print(f"{r['area']:44s} row count {r['n']} -> {r['m']}")
    print(f"\n{ok} read their input in either shape, {len(bad)} depend on the baked shape, {skipped} skipped")
    return 0


if __name__ == "__main__":
    sys.exit(main())
