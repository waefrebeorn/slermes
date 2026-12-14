#!/usr/bin/env python3
"""AUTO-GENERATED oracle for tools_mcp_oauth_manager (gen_oracle.py)."""
import os
import sys, json, os
sys.path.insert(0, os.path.expanduser("~/hermes-agent-dev"))
from tools.mcp_oauth_manager import (_make_hermes_provider_class, reset_manager_for_tests)

mism = 0; n = 0
for line in sys.stdin:
    line = line.strip()
    if not line.startswith('{'):
        continue
    rec = json.loads(line)
    n += 1
    fn = rec['func']
    ARGS = {
        'cli_tools_mcp_oauth_manager__make_hermes_provider_class': ('_make_hermes_provider_class', []),
        'cli_tools_mcp_oauth_manager_reset_manager_for_tests': ('reset_manager_for_tests', []),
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
