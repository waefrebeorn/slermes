#!/usr/bin/env python3
"""Oracle for upstream Hermes gateway/webhook_targets.py.

`is_known_platform` consults three things after the builtin set: the LEFT_CORE migration catalog (derived at import from
the machine's config) and the plugin platform registry (process state). Both are scripted per case through the fixture's
`left_core` / `registered` arrays, so the verdict is a property of the function and not of whichever plugins happen to be
installed here.
"""
import importlib.util
import json
import sys
import types
import os

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))
sys.stdin.reconfigure(encoding="utf-8", errors="replace")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

SCRIPT = {"left_core": [], "registered": []}

lc = types.ModuleType("hermes_cli.left_core_migration")
lc.LEFT_CORE = ()
pkg = sys.modules.get("hermes_cli") or types.ModuleType("hermes_cli")
pkg.__path__ = [os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), "hermes_cli")]
sys.modules["hermes_cli"] = pkg
sys.modules["hermes_cli.left_core_migration"] = lc
pkg.left_core_migration = lc

pr = types.ModuleType("gateway.platform_registry")


class _Registry:
    def is_registered(self, name):
        return name in SCRIPT["registered"]


pr.platform_registry = _Registry()
sys.modules["gateway.platform_registry"] = pr

SRC = os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), "gateway/webhook_targets.py")
spec = importlib.util.spec_from_file_location("whtarget_live", SRC)
live = importlib.util.module_from_spec(spec)
sys.modules["whtarget_live"] = live
spec.loader.exec_module(live)

cases = mism = 0
for line in sys.stdin:
    line = line.strip()
    if not line:
        continue
    try:
        r = json.loads(line)
    except Exception:
        continue
    func = r.get("func")
    SCRIPT["left_core"] = r.get("left_core") or []
    SCRIPT["registered"] = r.get("registered") or []
    lc.LEFT_CORE = tuple(types.SimpleNamespace(platform=p) for p in SCRIPT["left_core"])
    if func == "known":
        py = bool(live.is_known_platform(r["name"]))
    elif func == "dispatch":
        py = bool(live.is_dispatchable_target(r.get("target")))
    else:
        continue
    cases += 1
    got = r.get("out")
    if py != got:
        mism += 1
        print(f"MISMATCH {func} args={r} py={py!r} c={got!r}", file=sys.stderr)
print(f"ORACLE whtarget: {cases} cases, {mism} mismatches")
sys.exit(1 if mism else 0)
