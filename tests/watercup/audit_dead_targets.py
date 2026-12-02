#!/usr/bin/env python3
"""audit_dead_targets.py -- gates whose Python function no longer exists.

A gate names a module and a function in the quarry. When the quarry renames or
deletes that function, the twin calls None, every input raises TypeError
("'NoneType' object is not callable"), and the gate reports one divergence per
case -- which reads like the port being wrong. It is not: the C implementation is
DEAD CODE, and the gate cannot measure anything.

The runner now says so (verdict PY_TARGET_GONE). This tool answers the question
the verdict cannot: how many port gates point at functions that are gone, and
where they live.

    python tests/watercup/audit_dead_targets.py            # census
    python tests/watercup/audit_dead_targets.py --json     # machine-readable

Needs the quarry importable: QUARRY below, or $HERMES_QUARRY.
"""
import argparse
import importlib
import json
import os
import re
import sys

QUARRY = os.environ.get("HERMES_QUARRY", r"C:\Users\eman5\hermes-agent")
GATES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "gates")
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "build", "dead_targets.json")


def gate_names():
    for d in sorted(os.listdir(GATES)):
        gj = os.path.join(GATES, d, "gate.json")
        if not os.path.exists(gj):
            continue
        with open(gj, encoding="utf-8") as fh:
            g = json.load(fh)
        if g.get("kind") != "cup" or not g.get("py_fn"):
            continue
        yield d, g.get("py_module", ""), g["py_fn"]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--json", action="store_true")
    args = ap.parse_args()

    sys.path.insert(0, QUARRY)
    # Importing a quarantine module can print (plugin dependency warnings); the
    # census must stay readable, so those imports are muted.
    import contextlib
    import io
    rows, cache = [], {}
    for name, module, fn in gate_names():
        if not module:
            continue
        modname = re.sub(r"\.py$", "", module).replace("/", ".")
        if modname not in cache:
            try:
                with contextlib.redirect_stdout(io.StringIO()):
                    cache[modname] = importlib.import_module(modname)
            except Exception as exc:                       # module itself is gone
                cache[modname] = exc
        m = cache[modname]
        if isinstance(m, Exception):
            rows.append({"gate": name, "module": module, "fn": fn,
                         "why": "MODULE_IMPORT_FAILED: %s" % type(m).__name__})
        elif not hasattr(m, fn):
            rows.append({"gate": name, "module": module, "fn": fn,
                         "why": "NO_ATTR" if not fn.startswith("_") else "NO_ATTR_PRIVATE"})

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(rows, fh, indent=1)
        fh.write("\n")

    if args.json:
        print(json.dumps(rows))
        return 0

    print("gates pointing at a function the quarry no longer has: %d" % len(rows))
    per_module = {}
    for r in rows:
        per_module[r["module"]] = per_module.get(r["module"], 0) + 1
    for mod, n in sorted(per_module.items(), key=lambda kv: -kv[1])[:15]:
        print("  %4d  %s" % (n, mod))
    print("written: %s" % os.path.relpath(OUT, os.path.dirname(GATES)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
