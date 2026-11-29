#!/usr/bin/env python3
"""Audit `goto` that skips a variable's initialisation (-Wjump-misses-init).

WHY
---
`goto cleanup;` jumping forward past `json_t *h = sd2_seam(...)` leaves `h` holding an uninitialised stack slot, and
the cleanup block then runs `json_free(h)`. Measured consequence: scheduler_delivery_flow2 case 77 corrupted the heap
(0xC0000374) and surfaced later as a crash inside json_free() in main -- with no output at all, which reads exactly
like a port defect and is not one.

A regex scan of the tree produced 1,025 candidate sites and could not say which were real. The compiler can:
`-Wjump-misses-init` warns precisely for a jump that skips an initialisation. This tool collects that warning as
machine-readable rows, so the worklist is compiler-verified rather than guessed.

USAGE
  python tests/watercup/audit_goto_skips.py                 # full src/ sweep (slow), writes .testbin/goto_skips.jsonl
  python tests/watercup/audit_goto_skips.py --limit 200     # a slice, for a rate estimate
  python tests/watercup/audit_goto_skips.py --file src/cron/scheduler_delivery_flow2.c

Each row: {file, line, col, fn, raw}. Sort by file to plan a fix; a site is only a DEFECT when the skipped variable is
read in the label block (usually as free()/json_free()), so the worklist is a starting point, not a verdict.
"""
from __future__ import annotations

import collections
import concurrent.futures
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
CC = r"C:\winlibs\mingw64\bin\gcc.exe"
OUT = os.path.join(REPO, ".testbin", "goto_skips.jsonl")

INCLUDES = []
for d in ("include/compat", "include", "lib", "src", "src/cli", "src/cron", "src/gateway", "src/hermes_cli",
          "src/tools", "lib/libjson", "lib/libregex", "lib/libhash", "lib/libcrypto", "lib/libdb", "lib/libplugin",
          "lib/libskillusage", "lib/libmcp", "lib/libuuid", "lib/libhive", "lib/hive", "lib/libcron",
          "lib/libcredentialfiles", "lib/libcsv", "lib/libcurses_widget", "lib/libdifflib", "lib/libdotenv",
          "lib/libglob", "lib/libhttp", "lib/libomap", "lib/libpath", "lib/libproc", "lib/libtemplate",
          "lib/libtextwrap", "lib/libtui", "lib/libyaml", "lib/whisper_cpp/include"):
    INCLUDES += ["-I", d]
INCLUDES += ["-I", "C:/winlibs/extra-inc", "-I", "C:/winlibs/extra-inc/tre",
             "-D_GNU_SOURCE", "-include", "hermes_win32.h"]

RE_WARN = re.compile(r"^(?P<file>[^:]+):(?P<line>\d+):(?P<col>\d+): warning: jump skips variable initialization")


def scan(rel: str) -> list[dict]:
    r = subprocess.run([CC, "-fsyntax-only", "-Wjump-misses-init", rel] + INCLUDES,
                       cwd=REPO, capture_output=True, text=True)
    rows = []
    for line in r.stderr.splitlines():
        m = RE_WARN.match(line.strip())
        if m:
            rows.append({"file": m.group("file").replace("\\", "/"),
                         "line": int(m.group("line")), "col": int(m.group("col"))})
    return rows


def main() -> int:
    args = sys.argv[1:]
    limit = None
    only = None
    jobs = 8
    for i, a in enumerate(args):
        if a == "--limit" and i + 1 < len(args):
            limit = int(args[i + 1])
        if a == "--file" and i + 1 < len(args):
            only = args[i + 1]
        if a == "--jobs" and i + 1 < len(args):
            jobs = max(1, int(args[i + 1]))

    if only:
        files = [only.replace("\\", "/")]
    else:
        files = []
        for root, _d, fs in os.walk(os.path.join(REPO, "src")):
            for f in fs:
                if f.endswith(".c"):
                    files.append(os.path.relpath(os.path.join(root, f), REPO).replace("\\", "/"))
        files.sort()
    if limit:
        files = files[:limit]
    print(f"scanning {len(files)} file(s) with {jobs} job(s)")

    rows: list[dict] = []
    bad: list[str] = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as pool:
        futs = {pool.submit(scan, f): f for f in files}
        for fut in concurrent.futures.as_completed(futs):
            f = futs[fut]
            try:
                res = fut.result()
            except Exception as exc:  # keep going: one unbuildable file is not a reason to stop the sweep
                bad.append(f"{f}: {exc}")
                continue
            for r in res:
                r["fn"] = f
                rows.append(r)

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w", encoding="utf-8", newline="\n") as fh:
        for r in rows:
            fh.write(json.dumps(r, sort_keys=True) + "\n")

    per_file = collections.Counter(r["fn"] for r in rows)
    print(f"\n{len(rows)} jump-skips-initialisation warning(s) across {len(per_file)} file(s)")
    for f, n in per_file.most_common(12):
        print(f"  {n:5d}  {f}")
    if bad:
        print(f"{len(bad)} file(s) could not be scanned:")
        for b in bad[:5]:
            print("  " + b[:120])
    print(f"\nworklist: {os.path.relpath(OUT, REPO)}")
    print("A row is a CANDIDATE. It is a defect only when the skipped variable is read in the label block "
          "(usually free()/json_free()) -- confirm by reading before changing anything.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
