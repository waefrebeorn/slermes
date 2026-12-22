#!/usr/bin/env python3
"""Pre-dispatch / pre-commit workflow guard (make workflow-check).

Runs the reality scoreboard, the dead-port guard, and build health in that
order. On Windows the ambient PATH can carry WindowsApps git-bash stubs whose
sh/head/grep deny execution, so prefer the real MSYS2 tools before spawning.

Every step is bounded by a per-step budget (default 60s, the repo's standing
order); the health step is a FULL compile (syntax-only over every source,
~600s) and gets its own 900s budget. A step that exceeds its budget is a
design defect, not something to wait out: it is reported as TIMEOUT and the
guard exits non-zero.
"""
import argparse
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if Path(r'C:\msys64\usr\bin\sh.exe').exists():
    os.environ['PATH'] = r'C:\msys64\usr\bin;C:\winlibs\mingw64\bin;' + os.environ.get('PATH', '')
    os.environ.setdefault('WINLIBS', '/c/winlibs/mingw64')
    os.environ.setdefault('CFLAGS_EXTRA', '-I C:/winlibs/extra-inc')
    os.environ.setdefault('LIBRARY_PATH', 'C:/winlibs/extra-libs')
    os.environ.setdefault('ORACLE_LIBDIR', 'C:/winlibs/extra-libs')

# name, argv, per-step budget (seconds). health is a FULL compile (syntax-only over
# every source, ~600s) so it gets its own budget; the rest keep the 60s repo order.
STEPS = [
    ('parity', [sys.executable, str(ROOT / 'tests' / 'parity_reality.py')], 60),
    ('dead', [sys.executable, str(ROOT / 'tests' / 'check_dead_ports.py'),
              '--baseline', str(ROOT / 'docs' / 'dev' / 'dead-ports-baseline.json'),
              '--fail-on-wired-dead'], 60),
    ('health', [sys.executable, str(ROOT / 'tests' / 'verify_build_health.py'), '--no-link'], 900),
    # Evidence ratchet: fails when the number of gates that CAN discriminate drops,
    # or when a debt class (COPY/SHIM/MISSING/BROKEN) grows. Gate count is not a
    # measure of parity; this is the closest static proxy for one.
    ('evidence', [sys.executable, str(ROOT / 'tests' / 'check_gate_evidence.py')], 60),
]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--only', default='',
                    help='comma-separated step names to run (default: all)')
    ap.add_argument('--timeout', type=int, default=60,
                    help='per-step budget in seconds (default 60, the repo order)')
    a = ap.parse_args()

    want = {x.strip() for x in a.only.split(',') if x.strip()}
    steps = [s for s in STEPS if not want or s[0] in want]
    if not steps:
        print('workflow-check: no such steps: %s' % ', '.join(sorted(want)))
        return 2

    rc_all = 0
    for name, cmd, budget in steps:
        print('== %s (budget %ds)' % (name, budget), flush=True)
        try:
            rc = subprocess.run(cmd, cwd=ROOT, timeout=budget).returncode
        except subprocess.TimeoutExpired:
            print('TIMEOUT: %s exceeded %ds — chunk it (--only %s) or bound it; '
                  'do not wait out the budget' % (name, budget, name))
            rc_all = 3
            continue
        if rc:
            print('FAIL: %s rc=%d' % (name, rc))
            rc_all = rc
    return rc_all


if __name__ == '__main__':
    sys.exit(main())