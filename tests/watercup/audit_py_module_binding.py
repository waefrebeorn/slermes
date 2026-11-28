#!/usr/bin/env python3
"""Audit gate -> python binding: does each gate's py_fn actually exist in its py_module?

Three failure modes, all invisible to a cup verdict:

  OK            the declared py_module EXPOSES py_fn                   (defined there, or re-exported
                                                                      into it -- import + hasattr)
  MISSING       it does not                                           (component deleted or never
                                                                      there; no verdict on it can
                                                                      be honest)
  IMPORT_FAIL   the declared module cannot even be imported           (dead path, not a port gap)

This is independent of the harness-content check (a gate can have a real-looking harness and still
name a function that does not exist) and independent of the `classification` field.

Usage:
  python tests/watercup/audit_py_module_binding.py            report only
  python tests/watercup/audit_py_module_binding.py --apply    rewrite the unambiguous ones

--apply relabels MISSING and IMPORT_FAIL to DEAD_PATH with a relabel_note naming what was checked.
It never guesses a replacement module: a name that moved would need its gate rewritten to test the
new location, which is a port decision, not a metadata fix.
"""
import ast
import collections
import importlib
import json
import os
import sys

PY_ROOT = os.environ.get("HERMES_PY_ROOT", r"C:\Users\eman5\hermes-agent")
GATES = os.environ.get("WATERCUP_GATES", r"C:\Users\eman5\slermes\tests\watercup\gates")
CACHE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "build", "py_name_index.json")

SKIP_DIRS = {"venv", ".venv", "node_modules", ".git", "__pycache__", "site-packages", "sessions", "logs", "cache"}
# build artifacts and the slermes tree hold COPIES of the python sources; treating them as
# candidates would resolve every name to a stale copy.
ARTIFACT_MARKERS = ("/tests/watercup/build/", "/workspace/", "slermes/")


def build_index():
    """name -> sorted list of python files defining it (tree-wide)."""
    if os.path.isfile(CACHE):
        try:
            data = json.load(open(CACHE, encoding="utf-8"))
            if data.get("root") == PY_ROOT and data.get("names"):
                return data["names"]
        except Exception:
            pass
    index = collections.defaultdict(set)
    for root, dirs, files in os.walk(PY_ROOT):
        dirs[:] = [d for d in dirs if d not in SKIP_DIRS and not d.startswith(".")]
        for fn in files:
            if not fn.endswith(".py"):
                continue
            path = os.path.join(root, fn)
            try:
                tree = ast.parse(open(path, encoding="utf-8", errors="replace").read())
            except Exception:
                continue
            rel = os.path.relpath(path, PY_ROOT).replace("\\", "/")
            for node in ast.walk(tree):
                if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef)):
                    index[node.name].add(rel)
                elif isinstance(node, ast.Assign):
                    for t in node.targets:
                        if isinstance(t, ast.Name):
                            index[t.id].add(rel)
                elif isinstance(node, ast.AnnAssign) and isinstance(node.target, ast.Name):
                    index[node.target.id].add(rel)
    names = {k: sorted(v) for k, v in index.items()}
    os.makedirs(os.path.dirname(CACHE), exist_ok=True)
    json.dump({"root": PY_ROOT, "names": names}, open(CACHE, "w", encoding="utf-8"))
    return names


def canonical(paths):
    return [p for p in paths if not any(m in p for m in ARTIFACT_MARKERS)]


_MODULE_CACHE = {}


def module_exposes(mod, name):
    """Does the declared module actually expose `name`?  Import, don't trust the AST.

    The AST pass alone produced 1,426 false 'mislabeled' verdicts, because a module can re-export
    a name it does not define (agent/account_usage.py pulls `_fmt_usd` in from account_usage_nous).
    The twin resolves the name through the module, so hasattr() is the only check that matches what
    the gate will actually do at run time.
    """
    if mod not in _MODULE_CACHE:
        try:
            if PY_ROOT not in sys.path:
                sys.path.insert(0, PY_ROOT)
            _MODULE_CACHE[mod] = importlib.import_module(mod.replace("/", ".").removesuffix(".py"))
        except Exception as exc:  # noqa: BLE001 - any import failure means the module is unusable
            _MODULE_CACHE[mod] = (type(exc).__name__, str(exc)[:120])
    got = _MODULE_CACHE[mod]
    if isinstance(got, tuple):
        return "IMPORT_FAIL"
    return "OK" if hasattr(got, name) else "MISSING"


def main():
    apply = "--apply" in sys.argv
    index = build_index()
    print(f"python name index: {len(index)} names")

    verdicts = collections.Counter()
    fixed_dead = 0
    examples = collections.defaultdict(list)

    for name in sorted(os.listdir(GATES)):
        gp = os.path.join(GATES, name, "gate.json")
        if not os.path.isfile(gp):
            continue
        try:
            d = json.load(open(gp, encoding="utf-8"))
        except Exception:
            continue
        mod, fn = d.get("py_module") or "", d.get("py_fn") or ""
        if not mod or not fn:
            continue
        base = fn.split(".")[-1]
        files = index.get(base)
        if files and mod in files:
            verdict = "OK"                     # defined in the declared module
        else:
            verdict = module_exposes(mod, base)   # re-export check + authoritative answer
        verdicts[verdict] += 1
        if len(examples[verdict]) < 5:
            examples[verdict].append((name, d.get("classification"), mod, fn, (files or [])[:3]))

        if not apply:
            continue
        if verdict in ("MISSING", "IMPORT_FAIL"):
            if d.get("previous_classification") is None and d.get("classification"):
                d["previous_classification"] = d["classification"]
            if d.get("relabel_note") and d["relabel_note"] != d.get("previous_relabel_note"):
                d["previous_relabel_note"] = d["relabel_note"]
            d["classification"] = "DEAD_PATH"
            if verdict == "MISSING":
                d["relabel_note"] = (
                    f"phantom py_fn: {mod} does not expose {fn} (checked by import + hasattr, not by "
                    "reading the AST: a re-export still counts), so no verdict on this gate can measure "
                    "parity against it"
                )
            else:
                d["relabel_note"] = (
                    f"python module {mod} does not import, so {fn} can never be reached; the gate is a "
                    "dead path, not a port gap"
                )
            json.dump(d, open(gp, "w", encoding="utf-8"), indent=2)
            fixed_dead += 1

    for k in ("OK", "MISSING", "IMPORT_FAIL"):
        print(f"  {k:14s} {verdicts[k]}")
    if apply:
        print(f"relabelled DEAD_PATH: {fixed_dead}")
    else:
        print("\n(report only; pass --apply to rewrite)")
    for k, v in examples.items():
        print(f"\n{k} examples:")
        for e in v:
            print("  ", e[0][:62], "|", e[1], "|", e[2], "->", e[3], "|", e[4])


if __name__ == "__main__":
    main()
