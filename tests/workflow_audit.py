#!/usr/bin/env python3
"""Workflow audit: run every workflow this repo claims to have, and say which ones are broken.

The point is not to re-implement the workflows -- it is to stop discovering breakage one tool at a
time in the middle of other work. Each entry is a command a maintainer is expected to run, with the
argument list and a timeout; the audit records exit code and the last lines of output.

    python tests/workflow_audit.py              # fast set
    python tests/workflow_audit.py --all        # include the slow builds
    python tests/workflow_audit.py --only name1,name2
"""
import argparse
import os
import shlex
import subprocess
import sys
import time

REPO = os.environ.get('SLERMES_REPO') or os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BASH = r'C:\msys64\usr\bin\bash.exe'


def resolve_python():
    """Same resolver the Makefile uses, so the audit and the workflows agree."""
    try:
        r = subprocess.run([BASH, '-lc', 'cd "%s" && sh build/find-python.sh' % REPO.replace('\\', '/')],
                           capture_output=True, text=True, timeout=60)
        cand = (r.stdout or '').strip().splitlines()
        return cand[-1].strip() if cand else ''
    except Exception:
        return ''


PY = resolve_python() or sys.executable

# name -> (argv or shell string, timeout seconds, slow?)
WORKFLOWS = {
    'make-help': ('make help', 120, False),
    'make-workflow-check': ('make workflow-check', 120, False),  # runs parity+dead-ports+health (~55s)
    'make-watercup-index': ('make watercup-index', 120, False),
    'gate-apply-verdicts': ('"%s" tests/watercup/wc_apply_verdicts.py --help' % PY, 60, False),
    'watercup-one-gate': ('"%s" tests/watercup/wc_run.py real__hermes_state_py__workspace_key' % PY, 120, False),
    'watercup-list': ('"%s" tests/watercup/wc_run.py --list' % PY, 120, False),
    'make-check-dead-ports': ('make check-dead-ports', 90, False),
    'make-gate-evidence': ('make gate-evidence', 90, False),
    'make-parity': ('make parity', 3600, True),  # measured ~40 min: indexes 7k linked C files + the quarry
    'make-test-libs': ('make test-libs', 900, True),
    'make-build': ('make -j8 slermes', 2400, True),
    'make-test': ('make test', 1800, True),
    'make-static-analysis': ('make static-analysis', 900, True),
}


def run(name, cmd, timeout, with_env=True):
    args = [BASH, '-lc', ('source build/winlibs-env.sh >/dev/null 2>&1; ' if with_env else '') + cmd]
    t0 = time.time()
    try:
        r = subprocess.run(args, cwd=REPO, capture_output=True, text=True,
                           encoding='utf-8', errors='replace', timeout=timeout)
        rc, out = r.returncode, (r.stdout or '') + (r.stderr or '')
    except subprocess.TimeoutExpired:
        rc, out = 124, 'TIMEOUT after %ss' % timeout
    return {'name': name, 'cmd': cmd, 'rc': rc, 'secs': round(time.time() - t0, 1),
            'tail': '\n'.join(out.strip().splitlines()[-6:])}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--only', default='')
    ap.add_argument('--repo', default='')
    a = ap.parse_args()
    global REPO
    REPO = a.repo or os.environ.get('SLERMES_REPO') or REPO
    only = set(x.strip() for x in a.only.split(',') if x.strip())

    planned = [(n, w) for n, w in WORKFLOWS.items()
               if (not only or n in only) and (a.all or only or not w[2])]
    # A FULL run has been killed by an outer wrapper that was smaller than the sum of the per-workflow
    # timeouts (the nine fast+slow entries alone budget ~1.7h, and make-parity really takes ~40min).
    # Print the budget up front so whoever wraps this sizes the wrapper from measured numbers.
    budget = sum(w[1] for _, w in planned)
    print('workflow audit: %d workflow(s), declared timeout budget %ds (%.1fh)'
          % (len(planned), budget, budget / 3600.0), flush=True)

    results = []
    for name, (cmd, timeout, slow) in planned:
        res = run(name, cmd, timeout)
        results.append(res)
        status = 'PASS' if res['rc'] == 0 else ('SLOW/FAIL' if res['rc'] == 124 else 'FAIL')
        print('%-26s %-10s rc=%-4s %5ss' % (name, status, res['rc'], res['secs']), flush=True)
        if res['rc'] != 0:
            for line in res['tail'].splitlines():
                print('      | ' + line[:160], flush=True)
    bad = [r for r in results if r['rc'] != 0]
    print('\n%d workflow(s) run, %d broken' % (len(results), len(bad)))
    for r in bad:
        print('  BROKEN:', r['name'], '->', r['cmd'])
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
