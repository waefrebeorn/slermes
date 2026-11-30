#!/usr/bin/env python3
"""Port freshness: which mirrored Python modules changed upstream after we last touched the port?

`claims.json` dates the handful of claims on the public page. This dates the whole mirror, mechanically:

  for every `/* PoP: ... @ <py file>:<symbol> */` marker, remember the C file and the Python file it mirrors
  last-touch date of each, from one `git log --name-only` pass per repo
  report the pairs where the Python file is newer than the C file

A newer upstream file does not prove the port is wrong -- upstream may have changed something unrelated in that module. It
says "nobody has looked at this pair since upstream moved", which is the worklist order for re-verification.

Usage:
    python tests/watercup/port_freshness.py [--show 20] [--since 2026-06-01] [--write-json PATH]
"""
from __future__ import annotations

import argparse
import collections
import json
import os
import re
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
THERE = "C:/Users/eman5/hermes-agent"
MARKER = re.compile(r"/\*\s*PoP:\s*([A-Za-z_]\w*)\s*@\s*([^\s:*]+)\s*:\s*([^\s*]+)\s*\*/")

GIT = r"C:\Users\eman5\AppData\Local\hermes\tools\git-2.53.0-win32-x64\mingw64\bin\git.exe"
ENV = os.environ.copy()
ENV["GIT_EXEC_PATH"] = r"C:\Users\eman5\AppData\Local\hermes\tools\git-2.53.0-win32-x64\mingw64\libexec\git-core"
ENV.pop("GIT_CONFIG_GLOBAL", None)
ENV.pop("GIT_CONFIG_SYSTEM", None)


def touch_dates(repo: str, since: str) -> dict[str, str]:
    """path -> most recent commit date (YYYY-MM-DD), from a single history pass."""
    r = subprocess.run([GIT, "log", f"--since={since}", "--date=short", "--pretty=format:@%ad", "--name-only"],
                       cwd=repo, capture_output=True, text=True, env=ENV, errors="replace")
    out: dict[str, str] = {}
    day = None
    for line in r.stdout.split("\n"):
        line = line.strip()
        if not line:
            continue
        if line.startswith("@"):
            day = line[1:]
            continue
        if day and line not in out:      # newest first, so first sighting wins
            out[line.replace("\\", "/")] = day
    return out


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--show", type=int, default=20)
    ap.add_argument("--since", default="2026-01-01")
    ap.add_argument("--write-json", default=None)
    args = ap.parse_args()

    print(f"scanning markers (since {args.since}) ...", file=sys.stderr)
    pairs: dict[str, str] = {}           # py file -> c file (first seen)
    for base in ("src", "lib"):
        for root, _d, fs in os.walk(os.path.join(REPO, base)):
            for f in fs:
                if not f.endswith(".c"):
                    continue
                cp = os.path.join(root, f)
                txt = open(cp, encoding="utf-8", errors="replace").read()
                for m in MARKER.finditer(txt):
                    py = m.group(2)
                    if py.endswith(".py"):
                        pairs.setdefault(py.replace("\\", "/"), os.path.relpath(cp, REPO).replace("\\", "/"))
    print(f"{len(pairs)} mirrored .py modules", file=sys.stderr)

    ours = touch_dates(REPO, args.since)
    theirs = touch_dates(THERE, args.since)
    print(f"git dates: ours {len(ours)} paths, theirs {len(theirs)} paths", file=sys.stderr)

    stale, unknown = [], []
    for py, c in sorted(pairs.items()):
        t = theirs.get(py)
        o = ours.get(c)
        if t is None:
            unknown.append((py, c, "upstream file has no commit in window"))
            continue
        if o is None:
            unknown.append((py, c, "C file has no commit in window"))
            continue
        if t > o:
            stale.append((py, c, t, o))

    print(f"mirrored modules: {len(pairs)}  stale (upstream newer): {len(stale)}  unknown: {len(unknown)}")
    per_c = collections.Counter(c for _p, c, _t, _o in stale)
    print("\nby C file (most stale mirrors first):")
    for c, n in per_c.most_common(args.show):
        print(f"  {n:3d}  {c}")
    print("\nmost recent upstream moves we have not answered:")
    for py, c, t, o in sorted(stale, key=lambda x: x[2], reverse=True)[: args.show]:
        print(f"  them {t}  us {o}  {py:52s} -> {c}")

    if args.write_json:
        json.dump({"since": args.since, "mirrored": len(pairs), "stale": len(stale),
                   "unknown": len(unknown), "rows": [
                       {"py": p, "c": c, "theirs": t, "ours": o} for p, c, t, o in stale]},
                  open(args.write_json, "w", encoding="utf-8"), indent=1)
        print(f"\nwrote {args.write_json}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
