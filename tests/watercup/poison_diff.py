#!/usr/bin/env python3
"""Show WHICH FIELD a poison build changes, instead of just "MISMATCH func_name".

    python tests/watercup/poison_diff.py <area> [<area> ...]

For each area: bake against the poisoning libjson, run the fixture, and diff every produced case against the
fixture's recorded `out`. The point is to stop guessing where a stale-pointer defect lives: the changed field
usually names it ("token", "suffix", "error"), and the case name often names the input.

Only the first few differing fields per case are printed, and at most 4 cases per area.
"""

import json
import os
import sys

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
sys.path.insert(0, os.path.join(REPO, "tests"))
import bake_all_oracles as bake  # noqa: E402


def flat(o, p=""):
    if isinstance(o, dict):
        for k, v in o.items():
            yield from flat(v, p + "/" + str(k))
    elif isinstance(o, list):
        for i, v in enumerate(o):
            yield from flat(v, p + "[%d]" % i)
    else:
        yield p, o


def run(area):
    bake.POISON = True
    exe, why = bake.build(area)
    if not exe:
        print(f"{area}: BUILD_FAIL {why[:120]}")
        return
    fixture = os.path.join(REPO, "tests", "fixtures", area + ".jsonl")
    lines = [l for l in open(fixture, "rb").read().split(b"\n") if l.strip()]
    out = bake.subprocess.run([exe], input=b"\n".join(lines) + b"\n", capture_output=True).stdout
    # POSITIONAL pairing: several fixtures repeat the same `in` with different seams, so keying products by `in`
    # made a later case overwrite an earlier one and the diff blamed the wrong function (it reported shell_write_re
    # for what was really user_enabled).
    prod = []
    for l in out.decode("utf-8", "replace").split("\n"):
        if l.strip().startswith("{"):
            try:
                prod.append(json.loads(l))
            except ValueError:
                prod.append(None)
    shown = 0
    for idx, raw in enumerate(lines):
        exp = json.loads(raw)
        if idx >= len(prod):
            break
        got = prod[idx]
        if got is None:
            continue
        a, b = dict(flat(got.get("out"))), dict(flat(exp.get("out")))
        if json.dumps(got.get("out"), sort_keys=True) == json.dumps(exp.get("out"), sort_keys=True):
            continue
        print(f"\n{area} case={exp.get('case')!r} func={exp.get('func')}")
        for k in sorted(set(a) | set(b)):
            if a.get(k) != b.get(k):
                print(f"   {k}: poison={str(a.get(k))[:70]} | fixture={str(b.get(k))[:70]}")
        shown += 1
        if shown >= 4:
            break
    if not shown:
        print(f"{area}: no field differences against the fixture")
    for f in (exe, exe.replace(".exe", "_stubs.c")):
        try:
            os.remove(f)
        except OSError:
            pass


if __name__ == "__main__":
    for area in sys.argv[1:]:
        run(area)
