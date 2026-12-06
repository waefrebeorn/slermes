#!/usr/bin/env python3
"""quarantine_manifest_check.py -- the quarantine ledger must be true, not merely written.

A quarantine row is an assertion about the WORLD: "this area's reference is gone from the quarry, it was removed by
commit X on date D, and it went to destination Y". Written by hand, those assertions rot three ways:

  * the date drifts from the commit's real date (four rows said 2026-11-24 for commits dated 2026-11-28 -- the date was
    copied from the batch, not read from git),
  * the commit is wrong or no longer exists,
  * the oracle the row claims to have quarantined is not actually in tests/oracle_quarantine/.

This walks the ledger, asks git for each commit's committer date, checks the oracle file exists, and reports the areas
that are still sitting in tests/ (a row that claims a move that did not happen). Exit 1 on any lie.

Usage:
    python tests/quarantine_manifest_check.py [--quarry C:/path/to/hermes-agent]
"""
from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MANIFEST = os.path.join(REPO, "tests", "oracle_quarantine", "MANIFEST.md")
QUARANTINE = os.path.join(REPO, "tests", "oracle_quarantine")
GIT = os.environ.get("HERMES_GIT_EXE") or str(Path.home() / "AppData" / "Local" / "hermes" / "tools" / "git-2.53.0-win32-x64" / "mingw64" / "bin" / "git.exe")
if not os.path.isfile(GIT):
    GIT = "git"

ROW = re.compile(r"^\|\s*`([^`]+)`\s*\|\s*`([^`]+)`\s*\|\s*`([0-9a-f]{7,40})`\s*\|\s*(\d{4}-\d{2}-\d{2})\s*\|\s*([^|]+?)\s*\|")


def git_date(sha: str, quarry: str, cache: dict) -> str | None:
    if sha in cache:
        return cache[sha]
    env = os.environ.copy()
    env.pop("GIT_CONFIG_GLOBAL", None)
    env.pop("GIT_CONFIG_SYSTEM", None)
    for k in ("GIT_EXEC_PATH",):
        env.pop(k, None)
    run = subprocess.run([GIT, "show", "-s", "--format=%cs", sha], cwd=quarry,
                         capture_output=True, text=True, env=env)
    cache[sha] = run.stdout.strip() if run.returncode == 0 else None
    return cache[sha]


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--quarry", default=os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))
    args = ap.parse_args()
    bad, rows, cache = [], 0, {}
    with open(MANIFEST, encoding="utf-8") as fh:
        for line in fh:
            m = ROW.match(line)
            if not m:
                continue
            area, ref, sha, date, dest = m.groups()
            rows += 1
            real = git_date(sha, args.quarry, cache)
            if real is None:
                bad.append("%s: commit %s does not exist in %s" % (area, sha, args.quarry))
                continue
            if real != date:
                bad.append("%s: date says %s, commit %s is %s" % (area, date, sha, real))
            if not os.path.isfile(os.path.join(QUARANTINE, "oracle_%s.py" % area)):
                bad.append("%s: no tests/oracle_quarantine/oracle_%s.py" % (area, area))
            if os.path.isfile(os.path.join(REPO, "tests", "oracle_%s.py" % area)):
                bad.append("%s: still in tests/ -- the row claims a move that did not happen" % area)
    print("manifest rows: %d, distinct commits: %d" % (rows, len(cache)))
    for b in bad:
        print("BAD", b)
    print("VERDICT", "OK" if not bad else "BROKEN (%d)" % len(bad))
    return 0 if not bad else 1


if __name__ == "__main__":
    sys.exit(main())
