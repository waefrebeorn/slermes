#!/usr/bin/env python3
"""Find C functions that read the expected answer out of their own argument.

A "port" whose body tests ``arg[0] == '1'`` (a pre-computed state flag) or echoes a tab-encoded
``"state\\tresult"`` never computes anything: whatever the harness encodes is what comes back, so any
fixture suite -- however tailored -- will agree with the harness and prove nothing. Measured on this
tree: 2,208 such functions, and 2,889 gates sit on top of them.

These gates are not REAL_GAPs (the C does not attempt the behaviour) and not evidence of parity
either. The honest class is STUB_GATE, with the reason recorded.

Usage:
  python tests/watercup/audit_precomputed_ports.py            report
  python tests/watercup/audit_precomputed_ports.py --apply    withdraw PORTED claims over them
"""
import collections
import json
import os
import re
import sys

REPO = os.environ.get("SLERMES_REPO", r"C:\Users\eman5\slermes")
GATES = os.path.join(REPO, "tests", "watercup", "gates")

PAT_STATE = re.compile(r"arg\[0\]\s*==\s*'1'")
PAT_TAB = re.compile(r"strchr\(\s*arg\s*,\s*'\\t'\s*\)")
# a definition starts at column 0 and is not a prototype
RE_DEF = re.compile(r"^[A-Za-z_][A-Za-z0-9_ \t\*]*?\b([A-Za-z_]\w*)\s*\([^;]*$")


def scan_functions():
    """name -> file, for every function whose body carries the pre-computed-answer smell."""
    found = {}
    for root, _dirs, files in os.walk(os.path.join(REPO, "src")):
        for fn in files:
            if not fn.endswith(".c"):
                continue
            path = os.path.join(root, fn)
            lines = open(path, encoding="utf-8", errors="replace").read().split("\n")
            i = 0
            while i < len(lines):
                m = RE_DEF.match(lines[i])
                if not m or ";" in lines[i]:
                    i += 1
                    continue
                name = m.group(1)
                body, depth, j, started = [], 0, i, False
                while j < len(lines):
                    body.append(lines[j])
                    depth += lines[j].count("{") - lines[j].count("}")
                    if "{" in lines[j]:
                        started = True
                    if started and depth <= 0:
                        break
                    j += 1
                text = "\n".join(body)
                if PAT_STATE.search(text) or PAT_TAB.search(text):
                    found.setdefault(name, os.path.relpath(path, REPO))
                i = max(j, i + 1)
    return found


def main():
    apply = "--apply" in sys.argv
    stubs = scan_functions()
    print(f"pre-computed-answer functions: {len(stubs)}")

    classes = collections.Counter()
    affected = []
    for name in sorted(os.listdir(GATES)):
        gp = os.path.join(GATES, name, "gate.json")
        if not os.path.isfile(gp):
            continue
        try:
            d = json.load(open(gp, encoding="utf-8"))
        except Exception:
            continue
        c_fn = d.get("c_fn") or ""
        if c_fn not in stubs:
            continue
        classes[d.get("classification") or "(unset)"] += 1
        affected.append((name, c_fn, stubs[c_fn], d.get("classification"), gp, d))

    print(f"gates sitting on them: {len(affected)}")
    for k, v in classes.most_common():
        print(f"  {k:14s} {v}")

    if not apply:
        print("\n(report only; pass --apply to withdraw PORTED claims)")
        return

    moved = 0
    for name, c_fn, where, cls, gp, d in affected:
        if cls != "PORTED":
            continue
        d["previous_classification"] = "PORTED"
        if d.get("relabel_note"):
            d["previous_relabel_note"] = d["relabel_note"]
        d["classification"] = "STUB_GATE"
        d["relabel_note"] = (
            f"withdrawn: the C body of {c_fn} ({where}) reads the expected answer out of its own "
            "argument -- a state test (arg[0]=='1') or a tab-encoded 'state\\tresult' it echoes back -- "
            "so no fixture can make this gate fail. It proves the harness can encode a value, not that "
            "the port computes one."
        )
        json.dump(d, open(gp, "w", encoding="utf-8"), indent=2)
        moved += 1
    print(f"\nPORTED withdrawn -> STUB_GATE: {moved}")


if __name__ == "__main__":
    main()
