#!/usr/bin/env python3
"""audit_stub_coverage.py -- project-wide: does every oracle's stub answer for every symbol the live code imports?

The failure this replaces is `STUBHUNT_FAIL ImportError: cannot import name 'X' from 'Y'`, which only appears when a case
happens to reach the import, one area at a time, one bake at a time. This walks every oracle instead and reports the
whole class at once.

How it decides (deliberately conservative -- a false positive costs a wasted read, a false negative hides an area):

  1. Parse the oracle. Collect the DOTTED MODULES it stubs, from any of the three idioms in use:
         import_seam_module("a.b", {...})        modstub("a.b")        quarry_stub("a.b", ...)
     and the attribute names it gives each.
  2. Resolve each oracle's TARGET live file (SRC = ... or _quarry_src("...")) through tests/quarry_paths.
  3. Collect every `from M import a, b` in that live file -- module level AND inside function bodies, because the
     in-function ones are exactly the ones that only fire when a case reaches that branch.
  4. Report `M` stubbed by the oracle with at least one missing name.

Not decided here: whether the fix is a seam (branch-feeding) or a silent bind (leaf). That needs a human read of the call
site; the audit only proves the stub cannot answer.

Usage:
    python tests/audit_stub_coverage.py                 # summary + one line per gap
    python tests/audit_stub_coverage.py --json out.json # machine-readable
    python tests/audit_stub_coverage.py --only <area>   # one area
"""
from __future__ import annotations

import argparse
import ast
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import quarry_paths as qp  # noqa: E402

REPO = os.path.dirname(HERE)

STUB_CALLS = ("import_seam_module", "modstub", "quarry_stub", "_quarry_stub")
SRC_PAT = re.compile(r'_quarry_src\(\s*[\'"]([^\'"]+)[\'"]')
SRC_PAT2 = re.compile(r'SRC\s*=\s*[^"\n]*[\'"]([a-zA-Z_][\w/]*\.py)[\'"]')


def stubbed_modules(tree: ast.AST) -> dict[str, set[str]]:
    """{module: {attr, ...}} for every stubbing idiom, including attributes given as dict keys."""
    out: dict[str, set[str]] = {}
    for node in ast.walk(tree):
        if not isinstance(node, ast.Call):
            continue
        fn = node.func
        name = fn.id if isinstance(fn, ast.Name) else (fn.attr if isinstance(fn, ast.Attribute) else "")
        if name not in STUB_CALLS:
            continue
        if not node.args or not isinstance(node.args[0], ast.Constant) or not isinstance(node.args[0].value, str):
            continue
        mod = node.args[0].value
        attrs = out.setdefault(mod, set())
        # second positional arg or keywords: a dict literal of attribute names (import_seam_module)
        for arg in node.args[1:]:
            if isinstance(arg, ast.Dict):
                for k in arg.keys:
                    if isinstance(k, ast.Constant) and isinstance(k.value, str):
                        attrs.add(k.value)
        for kw in node.keywords:
            if isinstance(kw.value, ast.Dict):
                for k in kw.value.keys:
                    if isinstance(k, ast.Constant) and isinstance(k.value, str):
                        attrs.add(k.value)
        # `pkg("x")` / setattr loops: names assigned onto the stub afterwards are invisible here, so a
        # module that appears with NO attrs is reported as unknown rather than as a gap.
    return out


def live_imports(path: str, only_names: set[str] | None = None) -> dict[str, set[str]]:
    """{module: {name, ...}} for every `from M import a, b` the DRIVEN code can reach.

    `only_names` restricts the walk to the functions the oracle actually extracts. Without it the audit reads the whole
    live file and reports imports from functions no case ever calls -- which is how it produced ten "gaps" in two areas
    where the port models none of the calling functions at all. An import the oracle's own targets never reach is not a
    gap, it is a different file's business.
    """
    try:
        text = open(path, encoding="utf-8").read()
        tree = ast.parse(text)
    except Exception:
        return {}
    roots = [n for n in ast.walk(tree)
             if isinstance(n, (ast.FunctionDef, ast.AsyncFunctionDef))] if only_names is not None else [tree]
    if only_names is not None:
        roots = [n for n in roots if n.name in only_names]
    out: dict[str, set[str]] = {}
    for root in roots:
     for node in ast.walk(root):
        if isinstance(node, ast.ImportFrom) and node.module and node.level == 0:
            # The IMPORTED name, not the local alias: `from model_tools import _LEGACY_TOOL_ALIASES as _lta`
            # needs `_LEGACY_TOOL_ALIASES` on the stub, while `_lta` is a name only this file knows.
            names = {a.name for a in node.names if a.name != "*"}
            out.setdefault(node.module, set()).update(n for n in names if not n.startswith("__"))
    return out


def _import_candidates(tree: ast.AST) -> list[str]:
    """Quarry-relative paths for modules the oracle IMPORTS directly.

    367 oracles never spell a path: `from hermes_cli import anon_auth as _aa` (the quarry is already on sys.path via
    their own `sys.path.insert`). The import IS the location, so it is converted to a candidate and existence-checked.
    """
    out: list[str] = []
    for node in ast.walk(tree):
        mods: list[str] = []
        if isinstance(node, ast.ImportFrom) and node.module and node.level == 0:
            mods.append(node.module)
            mods.extend(node.module + "." + a.name for a in node.names if a.name != "*")
        elif isinstance(node, ast.Import):
            mods.extend(a.name for a in node.names)
        for mod in mods:
            rel = mod.replace(".", "/")
            out.append(rel + ".py")
            out.append(rel + "/__init__.py")
    return out


def _candidates_from_text(text: str) -> list[str]:
    """Every quarry-relative .py path the oracle mentions, in the four idioms actually in use.

    Measured across 2,518 oracles: 827 use `_QUARRY / "dir" / "file.py"`, 364 `Q + "/dir/file.py"`, 178 a literal
    absolute path, 47 `_quarry_src(...)`, and ~1,100 pass the path inline to their own `extract("C:/.../x.py")`.
    A regex over `SRC = ...` therefore misses 85% of them, which is why the first cut of this audit reported
    "0 gaps" -- it had scanned almost nothing.
    """
    out: list[str] = []
    for pat in (SRC_PAT, SRC_PAT2):
        out.extend(pat.findall(text))
    # absolute literals, e.g. os.path.join(os.environ.get("SLERMES_QUARRY", "<quarry>"), "gateway/x.py")
    for m in re.finditer(r'["\']([A-Za-z]:/[^"\']*hermes-agent/([^"\']+\.py))["\']', text):
        out.append(m.group(2))
    # `/`-joined Path segments: _QUARRY / "acp_adapter" / "gateway_server.py"
    # The `=` exclusion in the first cut made every `SRC = _QUARRY / "a" / "b.py"` line invisible -- the
    # assignment sign sits before the join, so the pattern never began. Match on the join itself.
    for m in re.finditer(r'/\s*("[^"\n]+"(?:\s*/\s*"[^"\n]+")+)\s*$', text, re.M):
        parts = re.findall(r'"([^"]+)"', m.group(1))
        if parts and parts[-1].endswith(".py"):
            out.append("/".join(parts))
    # os.path.join(QUARRY, "agent", "tool_executor.py") -- the most common idiom after the `/`-join form.
    for m in re.finditer(r'os\.path\.join\(\s*[^,\)]+,\s*("[^"\n]+"(?:\s*,\s*"[^"\n]+")+)\)', text):
        parts = re.findall(r'"([^"]+)"', m.group(1))
        if parts and parts[-1].endswith(".py"):
            out.append("/".join(parts))
    # Bare filename constants: `ROOT / "account_usage.py"` or extract("account_usage.py"), where the directory
    # comes from the oracle's own constant. 385 oracles do this, and without it they counted as unresolved.
    for m in re.finditer(r'["\']([A-Za-z_][A-Za-z0-9_]*\.py)["\']', text):
        out.append(m.group(1))
    # Q + "/tools/arg_coercion.py"
    for m in re.finditer(r'["\'](/[A-Za-z0-9_]+/[A-Za-z0-9_/]+\.py)["\']', text):
        out.append(m.group(1))
    return out


def driven_names(oracle_tree: ast.AST, live_path: str) -> set[str]:
    """Names the oracle drives: string constants it mentions that are also `def`s in the live file."""
    try:
        live_tree = ast.parse(open(live_path, encoding="utf-8").read())
    except Exception:
        return set()
    defs = {n.name for n in ast.walk(live_tree) if isinstance(n, (ast.FunctionDef, ast.AsyncFunctionDef))}
    mentioned = {n.value for n in ast.walk(oracle_tree)
                 if isinstance(n, ast.Constant) and isinstance(n.value, str)}
    return defs & mentioned


_BY_BASE: dict[str, list[str]] = {}


def _basename_index() -> dict[str, list[str]]:
    """{basename: [quarry-relative path, ...]} from the resolver's tracked-file list (already cached)."""
    if not _BY_BASE:
        for rel in qp._tracked():
            _BY_BASE.setdefault(os.path.basename(rel), []).append(rel)
    return _BY_BASE


def target_path(text: str, tree: ast.AST | None = None):
    """First mentioned path that actually resolves to a file under the quarry.

    385 oracles name their target as a BARE filename ("account_usage.py"), because they resolve it through their own
    directory constant. Treating that as unresolvable left 896 of 2,518 oracles unaudited -- so a unique basename is
    accepted, and an ambiguous one is refused rather than guessed (`paths.py` is a real collision).
    """
    for cand in _candidates_from_text(text):
        try:
            p = qp.quarry_src(cand if cand.startswith("/") else "/" + cand)
        except Exception:
            p = None
        if p and os.path.isfile(p):
            return p
        base = os.path.basename(cand)
        hits = _basename_index().get(base) or []
        if len(hits) == 1:
            full = os.path.join(qp.QUARRY, hits[0].replace("/", os.sep))
            if os.path.isfile(full):
                return full
    if tree is not None:
        # No path spelled out: score the imported modules by how many names the oracle drives, and take the best.
        mentioned = {n.value for n in ast.walk(tree) if isinstance(n, ast.Constant) and isinstance(n.value, str)}
        best, best_n = None, 0
        for cand in _import_candidates(tree):
            full = os.path.join(qp.QUARRY, cand.replace("/", os.sep))
            if not os.path.isfile(full):
                continue
            try:
                ltree = ast.parse(open(full, encoding="utf-8").read())
            except Exception:
                continue
            defs = {n.name for n in ast.walk(ltree) if isinstance(n, (ast.FunctionDef, ast.AsyncFunctionDef))}
            n = len(defs & mentioned)
            if n > best_n:
                best, best_n = full, n
        if best:
            return best
    return None


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--only")
    ap.add_argument("--json")
    a = ap.parse_args()

    rows = []
    oracles = sorted(f for f in os.listdir(HERE) if f.startswith("oracle_") and f.endswith(".py"))
    if a.only:
        oracles = [f for f in oracles if f[7:-3].startswith(a.only)]
    no_target = 0
    for f in oracles:
        path = os.path.join(HERE, f)
        try:
            text = open(path, encoding="utf-8", errors="replace").read()
            tree = ast.parse(text)
        except Exception:
            continue
        tgt = target_path(text, tree)
        if not tgt:
            no_target += 1
            continue
        stubs = stubbed_modules(tree)
        names = driven_names(tree, tgt)
        imports = live_imports(tgt, names) if names else live_imports(tgt)
        for mod, names in sorted(imports.items()):
            if mod not in stubs:
                continue
            have = stubs[mod]
            if not have:
                continue  # registered but no attributes parsed: unknown, not a proven gap
            missing = sorted(n for n in names if n not in have)
            if missing:
                rows.append({"area": f[7:-3], "module": mod, "missing": missing,
                             "target": os.path.relpath(tgt, os.path.dirname(HERE)).replace("\\", "/")})

    if a.json:
        json.dump(rows, open(a.json, "w", encoding="utf-8"), indent=1)

    # group by (module, symbol) so one fix can be seen to cover many areas
    by_sym: dict[tuple[str, str], list[str]] = {}
    for r in rows:
        for s in r["missing"]:
            by_sym.setdefault((r["module"], s), []).append(r["area"])
    print(f"oracles scanned: {len(oracles)}  (no resolvable target: {no_target})")
    print(f"areas with a proven stub gap: {len(rows)}   distinct (module, symbol) pairs: {len(by_sym)}")
    for (mod, sym), areas in sorted(by_sym.items(), key=lambda kv: -len(kv[1])):
        print(f"  {len(areas):3d}x  {mod}.{sym}   e.g. {', '.join(sorted(areas)[:4])}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
