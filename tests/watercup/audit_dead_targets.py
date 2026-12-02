#!/usr/bin/env python3
"""audit_dead_targets.py -- gates whose Python target no longer resolves.

A gate names a module and a function in the quarry. When the quarry renames or
deletes that target, the twin calls None, every input raises TypeError
("'NoneType' object is not callable"), and the gate reports one divergence per
case -- which reads like the port being wrong. It is not: the C implementation is
DEAD CODE and the gate measures nothing. The runner says so per run (verdict
PY_TARGET_GONE); this tool answers the corpus-wide question.

Resolution rules (a wrong rule here produces a lying census -- it did once):
  - the target may be DOTTED ("AccountUsageSnapshot.available"), so attributes
    are walked, not looked up whole;
  - the module may be a file the package import cannot reach, so a path-based
    import is the fallback;
  - a module that fails to import is reported separately from a missing
    attribute: "unknown" is not "gone".

    python tests/watercup/audit_dead_targets.py            # census
    python tests/watercup/audit_dead_targets.py --json     # machine-readable
"""
import argparse
import contextlib
import importlib
import importlib.util
import io
import json
import os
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
        if g.get("kind") != "cup" or not g.get("py_fn") or not g.get("py_module"):
            continue
        yield d, g["py_module"], g["py_fn"]


def load_module(rel):
    """Import the module named by a quarry-relative path, package or file."""
    modname = rel[:-3] if rel.endswith(".py") else rel
    modname = modname.replace("/", ".").replace("\\", ".")
    import_err = None
    try:
        return importlib.import_module(modname), None
    except Exception as exc:
        import_err = type(exc).__name__     # `exc` is unbound once the block ends
    path = os.path.join(QUARRY, rel.replace("\\", "/"))
    if os.path.exists(path):
        spec = importlib.util.spec_from_file_location("_quarry_target", path)
        if spec and spec.loader:
            mod = importlib.util.module_from_spec(spec)
            try:
                spec.loader.exec_module(mod)
                return mod, None
            except Exception as exc2:
                return None, type(exc2).__name__
    return None, import_err or "ImportFailed"


def resolves(mod, dotted):
    obj = mod
    for part in str(dotted).split("."):
        if not hasattr(obj, part):
            return False
        obj = getattr(obj, part)
    return True


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--json", action="store_true")
    args = ap.parse_args()

    sys.path.insert(0, QUARRY)
    rows, cache, unknown = [], {}, 0
    for name, module, fn in gate_names():
        if module not in cache:
            with contextlib.redirect_stdout(io.StringIO()):
                cache[module] = load_module(module)
        m, err = cache[module]
        if m is None:
            unknown += 1
            rows.append({"gate": name, "module": module, "fn": fn,
                         "why": "MODULE_UNIMPORTABLE: %s" % err})
        elif not resolves(m, fn):
            rows.append({"gate": name, "module": module, "fn": fn, "why": "GONE"})

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(rows, fh, indent=1)
        fh.write("\n")

    if args.json:
        print(json.dumps(rows))
        return 0

    gone = [r for r in rows if r["why"] == "GONE"]
    print("gates pointing at a target the quarry no longer has: %d" % len(gone))
    print("gates whose module could not be imported at all: %d (unknown, not gone)" % unknown)
    per_module = {}
    for r in gone:
        per_module[r["module"]] = per_module.get(r["module"], 0) + 1
    for mod, n in sorted(per_module.items(), key=lambda kv: -kv[1])[:15]:
        print("  %4d  %s" % (n, mod))
    print("written: %s" % os.path.relpath(OUT, os.path.dirname(GATES)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
