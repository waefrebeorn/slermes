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


# ---------------------------------------------------------------------------------------------------------------
# --confirm: turn the compiler's candidates into DEFECTS
#
# A warning is a candidate. It is a defect only when the variable the jump skips is actually freed/read by the label
# block. Two traps found by running this on the tree:
#   * a fixed-size window past the label spills into the NEXT function and "finds" frees that belong to it;
#   * matching by NAME alone flags shadowed variables (an inner `lr` is skipped while the outer `lr` is freed).
# So the label block is bounded by brace depth, and a site is confirmed only when the declaration sits at the SAME
# nesting depth as the label (i.e. it is the variable the label block actually sees).
#
# Validated against history: the pre-fix src/cron/scheduler_delivery_flow2.c yields exactly one row (664 'h' ->
# dtc_except from goto@662) and the fixed file yields none.
# ---------------------------------------------------------------------------------------------------------------

def _strip(text: str) -> str:
    """Blank comments and string bodies while preserving line structure."""
    out: list[str] = []
    i, n, state = 0, len(text), None
    while i < n:
        c = text[i]
        if state is None:
            if text.startswith("/*", i):
                state, out = "block", out + ["  "]; i += 2; continue
            if text.startswith("//", i):
                j = text.find("\n", i); j = n if j < 0 else j
                out.append(" " * (j - i)); i = j; continue
            if c == '"':
                state = "str"; out.append('"'); i += 1; continue
            if c == "'":
                state = "chr"; out.append("'"); i += 1; continue
            out.append(c); i += 1; continue
        if state == "block":
            if text.startswith("*/", i):
                state, out = None, out + ["  "]; i += 2; continue
            out.append("\n" if c == "\n" else " "); i += 1; continue
        q = '"' if state == "str" else "'"
        if c == "\\":
            out.append("  "); i += 2; continue
        if c == q:
            state, out = None, out + [q]; i += 1; continue
        out.append("\n" if c == "\n" else " "); i += 1
    return "".join(out)


def confirm(text: str) -> list[tuple[int, str, str, int]]:
    """(decl_line, var, label, goto_line) for sites where the skipped variable is freed by the label block."""
    L = _strip(text).split("\n")
    depth: list[int] = []
    cur = 0
    for line in L:
        depth.append(cur)
        cur += line.count("{") - line.count("}")
    labels: dict[str, int] = {}
    for i, line in enumerate(L):
        m = re.match(r"\s*([A-Za-z_]\w*):\s*$", line)
        if m and m.group(1) not in labels:
            labels[m.group(1)] = i
    found: list[tuple[int, str, str, int]] = []
    for i, line in enumerate(L):
        g = re.search(r"\bgoto\s+([A-Za-z_]\w*)", line)
        if not g:
            continue
        lab = g.group(1)
        li = labels.get(lab)
        if li is None or li <= i or depth[li] != depth[i]:
            continue
        end = li
        while end < len(L) and depth[end] >= depth[li]:
            end += 1
        block = "\n".join(L[li:end])
        freed = set(re.findall(r"(?:json_)?free\(\s*([A-Za-z_]\w*)\s*\)", block))
        if not freed:
            continue
        for j in range(i + 1, li):
            m = re.match(r"\s*(?:json_t|char|int|bool|double|size_t|long|unsigned)\s*\*?\s*(\w+)\s*=\s*([^;]+);", L[j])
            if m and m.group(1) in freed and not re.match(r"(NULL|nullptr|0)\s*$", m.group(2).strip()):
                if depth[j] == depth[li]:      # must be the variable the label block actually sees
                    found.append((j + 1, m.group(1), lab, i + 1))
    return found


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
    do_confirm = "--confirm" in args
    for i, a in enumerate(args):
        if a == "--limit" and i + 1 < len(args):
            limit = int(args[i + 1])
        if a == "--file" and i + 1 < len(args):
            only = args[i + 1]
        if a == "--jobs" and i + 1 < len(args):
            jobs = max(1, int(args[i + 1]))

    if do_confirm:
        total = 0
        rows = []
        for root, _d, fs in os.walk(os.path.join(REPO, "src")):
            for f in fs:
                if not f.endswith(".c"):
                    continue
                path = os.path.join(root, f)
                try:
                    txt = open(path, encoding="utf-8", errors="replace").read()
                except OSError:
                    continue
                hits = confirm(txt)
                if hits:
                    rel = os.path.relpath(path, REPO).replace("\\", "/")
                    rows.append({"file": rel, "sites": hits})
                    total += len(hits)
        with open(os.path.join(REPO, ".testbin", "goto_defects.json"), "w", encoding="utf-8", newline="\n") as fh:
            json.dump(rows, fh, indent=0)
        print(f"CONFIRMED defects: {total} site(s) in {len(rows)} file(s)")
        for r in rows:
            print(f"  {len(r['sites']):3d}  {r['file']}")
        return 0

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
