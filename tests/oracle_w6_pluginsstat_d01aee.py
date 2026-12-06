#!/usr/bin/env python3
"""Differential oracle for pm/plugins_state.py (gate w6_pluginsstat_d01aee).

Both helpers run LIVE.  Only the two filesystem reads `_enabled_from_config`
performs are scripted:

  installed_trees(plugins_dir)         <- the case's `trees` seam
  path_tree(plugins_dir, name, trees)  <- the case's `path_trees` seam

Everything else runs for real on both sides: `plugin_identity`, `plugin_listed`,
the LEFT_CORE legacy aliases (`legacy_plugin_alias` / `legacy_plugin_keys`), and
the selection loop itself.  The manifest read inside plugin_spellings is an
effect too, so it is replaced with the injected `manifest_name` seam.

Hermetic: HOME/USERPROFILE/HERMES_HOME point at a fresh temp dir and nothing is
written into the repo.

Pairs: the live function answers `(entry, tree)` tuples; JSON has no tuples, so
the shape compared is `[entry, tree-as-string-or-null]`.  A tree is rendered
with `Path.as_posix()` so a Windows/Posix difference in `str(Path)` cannot make
an agreeing port look wrong.
"""
import importlib.util, json, os, sys, tempfile, types
from pathlib import Path
import os

_TMP = tempfile.mkdtemp(prefix="w6_pluginsstat_")
os.environ["HOME"] = _TMP
os.environ["USERPROFILE"] = _TMP
os.environ["HERMES_HOME"] = _TMP

sys.stdin.reconfigure(encoding="utf-8", errors="replace")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

Q = os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent")
if Q not in sys.path:
    sys.path.insert(0, Q)

PKG = "w6_pluginsstat_live_pkg"
pkg = types.ModuleType(PKG)
pkg.__path__ = [Q + "/pm"]
sys.modules[PKG] = pkg
spec = importlib.util.spec_from_file_location(PKG + ".plugins_state", Q + "/pm/plugins_state.py")
live = importlib.util.module_from_spec(spec)
sys.modules[PKG + ".plugins_state"] = live
spec.loader.exec_module(live)

import hermes_cli.plugin_identity as pi
import pm.plugin_declarations as pd
_real_it, _real_pt = pi.installed_trees, pi.path_tree
_real_nmf, _real_rm = pd.native_manifest_file, pd.read_native_manifest


def compute_enabled(r):
    cfg = r.get("config", {})
    pdir = None
    if "trees" in r:  # plugins_dir is not None: installed_trees is read
        pdir = Path("/plugins")
        scripted = {Path(p): frozenset(ids) for p, ids in (r.get("trees") or [])}
        ptrees = r.get("path_trees") or {}
        pi.installed_trees = lambda _d, unreadable=None: dict(scripted)

        def _path_tree(_dir, entry, _trees, **_kw):
            v = ptrees.get(entry)
            return (Path(v[0]), frozenset(v[1])) if v is not None else None

        pi.path_tree = _path_tree
    try:
        res = live._enabled_from_config(cfg, pdir)
    finally:
        pi.installed_trees, pi.path_tree = _real_it, _real_pt
    return [[name, (tree.as_posix() if tree is not None else None)] for name, tree in res]


def compute(r):
    func = r.get("func")
    if func == "enabled":
        return compute_enabled(r)
    if func == "spellings":
        manifest = r.get("manifest_name") or None
        if manifest is not None:
            pd.native_manifest_file = lambda d: "injected-manifest"
            pd.read_native_manifest = lambda f: {"name": manifest}
        else:
            pd.native_manifest_file = lambda d: None
            pd.read_native_manifest = _real_rm
        try:
            res = live.plugin_spellings(Path(r.get("dir_name", "")), r.get("key") or None)
            return sorted(res)
        finally:
            pd.native_manifest_file, pd.read_native_manifest = _real_nmf, _real_rm
    return None


cases = mism = 0
for line in sys.stdin:
    line = line.strip()
    if not line:
        continue
    try:
        r = json.loads(line)
    except Exception:
        continue
    if r.get("func") is None:
        continue
    cases += 1
    py = compute(r)
    got = r.get("out")
    if py != got:
        mism += 1
        print(f"MISMATCH {r.get('func')} args={r} py={py!r} c={got!r}", file=sys.stderr)
print(f"ORACLE w6_pluginsstat_d01aee: {cases} cases, {mism} mismatches")
sys.exit(1 if mism else 0)
