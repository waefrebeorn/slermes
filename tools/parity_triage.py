#!/usr/bin/env python3
"""parity_triage.py -- classify every misfiled port so only real work is left.

"MISFILED" from parity_map.py is three different situations, and only the first
is mechanical:

  MISLABEL          the PoP names a module+function that does not exist there, but
                    the function DOES exist in the module the file is named after.
                    Fix = correct the comment. Zero risk, no code moves.
  CROSS_MODULE      the claimed function really lives in the claimed module (often
                    a private method) and the C copy lives beside that module's
                    helpers. The label is right; the FILE is the other module's.
                    Fix = move code (needs the file-local helpers), not a rename.
  NAME_DRIFT        the function exists in the claimed module AND in the module the
                    file is named after (or neither). Needs a human read.

    python tools/parity_triage.py           # report + parity/triage.json
    python tools/parity_triage.py --fix     # apply the MISLABEL corrections
"""
import argparse
import ast
import json
import os
import re
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
QUARRY = os.environ.get("HERMES_QUARRY", r"C:\Users\eman5\hermes-agent")
MANIFEST = os.path.join(REPO, "parity", "manifest.json")
OUT = os.path.join(REPO, "parity", "triage.json")
POP = re.compile(r"(/\*\s*PoP:\s*)([A-Za-z0-9_]+)(\s*@\s*)([A-Za-z0-9_./-]+\.py)(\s*:\s*)([A-Za-z0-9_]+)(\s*\*/)")


def module_functions(rel):
    """Top-level and method names defined in a quarry module, or None."""
    path = os.path.join(QUARRY, rel.replace("/", os.sep))
    if not os.path.exists(path):
        return None
    try:
        with open(path, encoding="utf-8", errors="replace") as fh:
            tree = ast.parse(fh.read())
    except (OSError, SyntaxError):
        return None
    names = set()
    for node in ast.walk(tree):
        if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef)):
            names.add(node.name)
    return names


def own_module(rel):
    """src/agent/foo_gaps.c -> agent/foo.py candidates, longest prefix first."""
    base = rel[len("src/"):]
    stem = base[:-2]
    stem = re.sub(r"(_gaps\d*|_ports|_flow\d*|_helpers|_impl|_wrappers|_pure)$", "", stem)
    return stem + ".py"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--fix", action="store_true")
    args = ap.parse_args()

    with open(MANIFEST, encoding="utf-8") as fh:
        rows = json.load(fh)["rows"]

    cache = {}
    def fns(mod):
        if mod not in cache:
            cache[mod] = module_functions(mod)
        return cache[mod]

    out = []
    for row in rows:
        if row["status"] != "MISFILED":
            continue
        claimed_mod = row["python"]
        home = row["annotated_home"]
        path = os.path.join(REPO, home)
        try:
            with open(path, encoding="utf-8", errors="replace") as fh:
                text = fh.read()
        except OSError:
            continue
        own = own_module(home)
        claimed_fns = fns(claimed_mod)
        own_fns = fns(own)

        for m in POP.finditer(text):
            py_fn = m.group(6)
            claimed = m.group(4)
            if claimed != claimed_mod:
                continue
            if claimed_fns is None:
                kind, note = "UNKNOWN", "claimed module does not parse"
            elif py_fn in claimed_fns and own_fns is not None and py_fn in own_fns:
                kind, note = "NAME_DRIFT", "defined in both %s and %s" % (claimed_mod, own)
            elif py_fn in claimed_fns:
                kind, note = "CROSS_MODULE", "lives in %s; port sits in %s" % (claimed_mod, home)
            elif own_fns is not None and py_fn in own_fns:
                kind, note = "MISLABEL", "exists in %s, not in %s" % (own, claimed_mod)
            else:
                kind, note = "UNKNOWN", "not found in either module"
            out.append({"c_file": home, "py_fn": py_fn, "claimed": claimed,
                        "own_module": own, "kind": kind, "note": note,
                        "line": text[:m.start()].count("\n") + 1})

    counts = {}
    for r in out:
        counts[r["kind"]] = counts.get(r["kind"], 0) + 1

    with open(OUT, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(out, fh, indent=1)
        fh.write("\n")

    print("%d misfiled annotation(s):" % len(out))
    for k, v in sorted(counts.items(), key=lambda kv: -kv[1]):
        print("  %-14s %d" % (k, v))

    if not args.fix:
        print("written: parity/triage.json  (run --fix to correct the MISLABEL rows)")
        return 0

    fixed = 0
    by_file = {}
    for r in out:
        if r["kind"] == "MISLABEL":
            by_file.setdefault(r["c_file"], []).append(r)
    for rel, items in by_file.items():
        path = os.path.join(REPO, rel)
        with open(path, encoding="utf-8", errors="replace") as fh:
            text = fh.read()
        for r in items:
            old = "@ %s:%s" % (r["claimed"], r["py_fn"])
            new = "@ %s:%s" % (r["own_module"], r["py_fn"])
            if old not in text:
                continue
            text = text.replace(old, new, 1)
            fixed += 1
        with open(path, "w", encoding="utf-8", newline="\n") as fh:
            fh.write(text)
    print("relabelled %d annotation(s) in %d file(s)" % (fixed, len(by_file)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
