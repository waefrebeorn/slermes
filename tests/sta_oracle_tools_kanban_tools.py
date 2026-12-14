#!/usr/bin/env python3
"""AUTO-GENERATED oracle for tools_kanban_tools (gen_oracle.py)."""
import os
import sys, json, os
sys.path.insert(0, os.path.expanduser("~/hermes-agent-dev"))
from tools.kanban_tools import (_check_kanban_mode, _check_kanban_orchestrator_mode, _goal_judge_available, _profile_has_kanban_toolset)

mism = 0; n = 0
for line in sys.stdin:
    line = line.strip()
    if not line.startswith('{'):
        continue
    rec = json.loads(line)
    n += 1
    fn = rec['func']
    ARGS = {
        'profile_has_kanban_toolset': ('_profile_has_kanban_toolset', []),
        'check_kanban_mode': ('_check_kanban_mode', []),
        'check_kanban_orchestrator_mode': ('_check_kanban_orchestrator_mode', []),
        'goal_judge_available': ('_goal_judge_available', []),
    }
    if fn not in ARGS:
        continue
    pyf, pargs = ARGS[fn]
    try:
        exp = (pyf if callable(pyf) else globals()[pyf])(*pargs)
    except Exception as e:
        print('PYERR', fn, e); continue
    got = rec['ret']
    if isinstance(exp, str): exp = exp
    if got != exp:
        # loose compare for floats / bool/int
        ok = False
        try:
            if abs(float(got) - float(exp)) < 1e-6: ok = True
        except Exception: pass
        if not ok:
            mism += 1
            print('MISMATCH', fn, 'got', got, 'exp', exp)
print("AUTO oracle: %d cases, %d mismatches" % (n, mism))
sys.exit(1 if mism else 0)
