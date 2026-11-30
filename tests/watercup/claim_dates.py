#!/usr/bin/env python3
"""Verify every dated claim in docs/claims.json against git, and render the table.

Why this exists: a date typed by hand is a memory, and memory is what this project keeps getting caught by. Every date in
the claims file must come from a commit SHA, and this checks that the SHA exists and that its date matches what the file
says. A claim whose date has drifted fails loudly.

Checks per claim:
  * `established.sha` exists in our repo and its commit date == established.date
  * `upstream.sha` (when present) exists in the upstream repo and its date matches
  * `caught_up` is null or a real commit -- "we caught up" is only true with a commit behind it
  * lag_days, when present, equals (established - upstream) in days

Usage:
    python tests/watercup/claim_dates.py            # check + print table
    python tests/watercup/claim_dates.py --write    # rewrite the table in docs/better-than-them.md
"""
from __future__ import annotations

import argparse
import datetime as dt
import json
import os
import re
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CLAIMS = os.path.join(REPO, "docs", "claims.json")
PAGE = os.path.join(REPO, "docs", "better-than-them.md")
BEGIN, END = "<!-- CLAIM-TABLE:BEGIN -->", "<!-- CLAIM-TABLE:END -->"

GIT = r"C:\Users\eman5\AppData\Local\hermes\tools\git-2.53.0-win32-x64\mingw64\bin\git.exe"
ENV = os.environ.copy()
ENV["GIT_EXEC_PATH"] = r"C:\Users\eman5\AppData\Local\hermes\tools\git-2.53.0-win32-x64\mingw64\libexec\git-core"
ENV.pop("GIT_CONFIG_GLOBAL", None)
ENV.pop("GIT_CONFIG_SYSTEM", None)


def commit_date(repo: str, sha: str) -> str | None:
    r = subprocess.run([GIT, "show", "-s", "--date=short", "--format=%ad", sha],
                       cwd=repo, capture_output=True, text=True, env=ENV)
    out = r.stdout.strip()
    return out or None


def check(cfg: dict) -> list[str]:
    errors: list[str] = []
    ours, theirs = cfg["repos"]["ours"], cfg["repos"]["theirs"]
    for c in cfg["claims"]:
        cid = c["id"]
        est = c.get("established")
        if est:
            got = commit_date(ours, est["sha"])
            if got is None:
                errors.append(f"{cid}: established sha {est['sha']} not in our repo")
            elif got != est["date"]:
                errors.append(f"{cid}: established date says {est['date']}, commit says {got}")
        up = c.get("upstream")
        if up:
            got = commit_date(theirs, up["sha"])
            if got is None:
                errors.append(f"{cid}: upstream sha {up['sha']} not in upstream repo")
            elif got != up["date"]:
                errors.append(f"{cid}: upstream date says {up['date']}, commit says {got}")
        cu = c.get("caught_up")
        if cu:
            got = commit_date(theirs, cu["sha"])
            if got is None:
                errors.append(f"{cid}: caught_up sha {cu['sha']} not in upstream repo")
            elif got != cu["date"]:
                errors.append(f"{cid}: caught_up date says {cu['date']}, commit says {got}")
        if "lag_days" in c and est and up:
            a = dt.date.fromisoformat(up["date"])
            b = dt.date.fromisoformat(est["date"])
            if (b - a).days != c["lag_days"]:
                errors.append(f"{cid}: lag_days says {c['lag_days']}, commits say {(b - a).days}")
    return errors


def table(cfg: dict) -> str:
    rows = ["| id | claim | we did it | they did it | caught up | status |",
            "| --- | --- | --- | --- | --- | --- |"]
    for c in cfg["claims"]:
        est = c.get("established") or {}
        up = c.get("upstream") or {}
        cu = c.get("caught_up") or {}
        kind = c.get("kind", "")
        lag = c.get("lag_days")
        if kind == "superior-ungated":
            status = f"ahead by inspection, ungated (lag {lag}d)" if lag else "ahead by inspection, ungated"
        elif kind == "closed-gap":
            status = f"closed, lagged {lag}d" if lag else "closed"
        elif kind == "measured":
            status = "measured"
        else:
            status = kind
        rows.append("| {id} | {claim} | {we} | {they} | {cu} | {st} |".format(
            id=c["id"], claim=c["claim"],
            we=f"{est.get('date','—')} `{est.get('sha','')[:10]}`" if est else "—",
            they=f"{up.get('date','—')} `{up.get('sha','')[:10]}`" if up else "—",
            cu=f"{cu.get('date')} `{cu.get('sha','')[:10]}`" if cu else "—",
            st=status))
    rows.append("")
    rows.append(f"Dates generated from commit SHAs by `tests/watercup/claim_dates.py`; registry in `docs/claims.json`. "
                f"Last verified: **{cfg.get('verified_on','—')}**.")
    return "\n".join(rows)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--write", action="store_true")
    args = ap.parse_args()
    cfg = json.load(open(CLAIMS, encoding="utf-8"))
    errors = check(cfg)
    body = table(cfg)
    if args.write:
        page = open(PAGE, encoding="utf-8").read()
        if BEGIN in page and END in page:
            page = re.sub(re.escape(BEGIN) + r".*?" + re.escape(END), BEGIN + "\n" + body + "\n" + END, page, flags=re.S)
        else:
            page = page.rstrip() + "\n\n## Dated claims\n\n" + BEGIN + "\n" + body + "\n" + END + "\n"
        open(PAGE, "w", encoding="utf-8", newline="\n").write(page)
    print(body)
    if errors:
        print(f"\n{len(errors)} DATE ERROR(S):")
        for e in errors:
            print("  " + e)
        return 1
    print(f"\nall {len(cfg['claims'])} claims verified against git")
    return 0


if __name__ == "__main__":
    sys.exit(main())
