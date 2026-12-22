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
import shutil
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


def _has_yaml(p):
    try:
        return subprocess.run([p, '-c', 'import yaml'],
                              capture_output=True).returncode == 0
    except Exception:
        return False


# Watercup runners need PyYAML; the default interpreter may not have it. Prefer a
# deps-capable python (the quarry venv sibling, then any python3 on PATH) so the
# watercup entries don't fail a dependency check that isn't a workflow defect.
if not _has_yaml(PY):
    for _cand in (os.path.join(os.path.dirname(REPO), 'hermes-agent', '.venv', 'Scripts', 'python.exe'),
                  shutil.which('python3'), shutil.which('python')):
        if _cand and os.path.exists(_cand) and _has_yaml(_cand):
            PY = _cand
            break

# name -> (argv or shell string, timeout seconds, slow?)
WORKFLOWS = {
    'make-help': ('make help', 120, False),
    'make-workflow-check': ('make workflow-check', 960, False),  # parity+dead+health(full compile ~600s)+evidence (~700s)
    'make-watercup-index': ('make watercup-index', 120, True),  # heavy index rebuild ~84s (>60s order); FULL=1 includes it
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
    # cd into REPO inside the shell too: a wrong inherited cwd (this shell's
    # /home/eman5 -> C:\msys64\home\eman5 mapping) must not break the sub-command.
    repo_n = REPO.replace('\\', '/')
    py_n = (PY or 'python3').replace('\\', '/')
    bindir = os.path.dirname(py_n).replace('\\', '/')
    inner = ('cd "%s" && export SLERMES_PYTHON="%s" && export PATH="%s:$PATH" && '
            % (repo_n, py_n, bindir))
    args = [BASH, '-lc', inner + ('source build/winlibs-env.sh >/dev/null 2>&1; ' if with_env else '') + cmd]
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
    # Windows cp1252 stdout can't encode workflow output containing UTF-8/replacement
    # chars (crashes at the print on line 121). Reconfigure to utf-8 with replace so
    # printing never aborts the audit.
    try:
        sys.stdout.reconfigure(encoding='utf-8', errors='replace')
        sys.stderr.reconfigure(encoding='utf-8', errors='replace')
    except Exception:
        pass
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
