#!/usr/bin/env python3
"""Oracle for literal constants of plugins/platforms/telegram/dashboard_card.py."""
import importlib, importlib.util, json, os, sys
import os
sys.stdin.reconfigure(encoding="utf-8", errors="replace")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")
Q = os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent")
sys.path.insert(0, Q)
SRC = os.path.join(Q, 'plugins/platforms/telegram/dashboard_card' + ".py")
def _load_live():
    parts = 'plugins/platforms/telegram/dashboard_card'.split("/")
    for i in range(1, len(parts)):
        pname = ".".join(parts[:i])
        if pname in sys.modules: continue
        pdir = os.path.join(Q, *parts[:i])
        init = os.path.join(pdir, "__init__.py")
        sp = importlib.util.spec_from_file_location(pname, init, submodule_search_locations=[pdir])
        pm = importlib.util.module_from_spec(sp); sys.modules[pname] = pm
        try: sp.loader.exec_module(pm)
        except Exception: pass
    name = ".".join(parts)
    sp = importlib.util.spec_from_file_location(name, SRC)
    live = importlib.util.module_from_spec(sp); sys.modules[name] = live
    sp.loader.exec_module(live)
    return live
live = _load_live()
def is_lit(v):
    if callable(v): return False
    if isinstance(v, (list, tuple, set, frozenset)): return all(is_lit(x) for x in v)
    if isinstance(v, dict): return all(is_lit(x) for x in v.values())
    return isinstance(v, (str, int, float, bool, type(None)))
def compat(v):
    if isinstance(v, (set, frozenset)): return [compat(x) for x in sorted(v, key=repr)]
    if isinstance(v, (list, tuple)): return [compat(x) for x in v]
    if isinstance(v, dict): return {str(k): compat(x) for k, x in v.items() if is_lit(x)}
    if isinstance(v, int) and abs(v) > 9007199254740992: return str(v)
    return v
names = ["DASHBOARD_CARD"]
py = {n: compat(getattr(live, n)) for n in names}
cases = mism = 0
for line in sys.stdin:
    line = line.strip()
    if not line: continue
    try: r = json.loads(line)
    except Exception: continue
    if r.get("func") != "constants": continue
    cases += 1
    got = r.get("out")
    if py != got:
        mism += 1
        print(f"MISMATCH cn_fad49a65cf py={py!r} c={got!r}", file=sys.stderr)
print("ORACLE cn_fad49a65cf: %d cases, %d mismatches" % (cases, mism))
sys.exit(1 if mism else 0)
