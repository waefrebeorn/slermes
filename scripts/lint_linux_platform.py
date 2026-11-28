#!/usr/bin/env python3
"""Check C sources against the LINUX data model, not the Windows one.

Why this exists
    Every other check in this repo runs under mingw gcc on Windows, so anything that depends on the
    platform's type sizes goes unmeasured: `long` is 4 bytes on LLP64 Windows and 8 on LP64 Linux, a
    `%ld`/`long` pair is silently fine here and wrong there, and buffer arithmetic that happens to work
    with 32-bit longs can overflow on the target. cppcheck models the platform explicitly, so
    `--platform=unix64` scores the same source against the sizes Linux will actually use. It is a static
    analyser, not a compiler: no Linux headers or toolchain are required, which is what makes it the
    lightest way to ask "would this be right on Linux?" from a Windows box.

    Measured on one afternoon's edits: 204 findings, of which the ERROR class found a real off-by-one
    write (yaml_body[8192] with body_len allowed to equal 8192), a printf whose format had three %s for
    four arguments (dropping a closing paren from every line it printed), five `x = realloc(x, ...)`
    sites that lose the old block and dereference NULL on failure, and a leaked malloc result.

Usage
    python scripts/lint_linux_platform.py                 # files changed vs HEAD
    python scripts/lint_linux_platform.py a.c b.c         # explicit files
    python scripts/lint_linux_platform.py --all src/agent # every .c under a path
    python scripts/lint_linux_platform.py --strict        # keep OOM-path warnings

Exit code is 1 when anything at error severity is reported (realloc mistakes, leaks, out-of-bounds,
printf argument counts). OOM-path warnings are suppressed by default: this tree does not check
allocation results, so `nullPointerOutOfMemory` fires on most nontrivial functions and buries the
findings that matter. `--strict` turns them back on.
"""
from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CPPCHECK = os.environ.get("CPPCHECK", r"C:/winlibs/mingw64/bin/cppcheck")
INCLUDES = [
    "-I", "include", "-I", "lib", "-I", "src", "-I", "lib/libjson",
    "-I", "lib/libplugin", "-I", "lib/libskillusage", "-I", "lib/libdb",
    "-I", "lib/libdatetime", "-I", "include/compat",
]
SUPPRESS = ["missingIncludeSystem", "missingInclude"]
# This tree does not check allocation results anywhere, so these fire constantly.
NOISY = ["nullPointerOutOfMemory", "nullPointerArithmeticOutOfMemory"]
LINE = re.compile(r"^(?P<file>[^:]+):(?P<line>\d+):(?P<col>\d+): (?P<sev>error|warning): (?P<msg>.*?)(?: \[(?P<id>[\w]+)\])?$")


def changed_c_files() -> list[str]:
    out = subprocess.run(["git", "-C", REPO, "diff", "--name-only", "HEAD"], capture_output=True, text=True)
    files = [f for f in out.stdout.split() if f.endswith(".c")]
    return [f for f in files if os.path.isfile(os.path.join(REPO, f))]


def all_c_files(roots: list[str]) -> list[str]:
    found = []
    for root in roots:
        for dirpath, dirnames, filenames in os.walk(os.path.join(REPO, root)):
            dirnames[:] = [d for d in dirnames if d not in (".git", "__pycache__", "build", ".testbin")]
            for fn in filenames:
                if fn.endswith(".c"):
                    found.append(os.path.relpath(os.path.join(dirpath, fn), REPO))
    return sorted(found)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="*")
    ap.add_argument("--all", nargs="+", metavar="DIR")
    ap.add_argument("--strict", action="store_true")
    ap.add_argument("--quiet", action="store_true")
    args = ap.parse_args()

    if args.files:
        files = args.files
    elif args.all:
        files = all_c_files(args.all)
    else:
        files = changed_c_files()
    if not files:
        print("no .c files to check")
        return 0

    cmd = [CPPCHECK, "--platform=unix64", "--std=c11", "--enable=portability,warning", "--quiet", *INCLUDES]
    for s in SUPPRESS:
        cmd.append(f"--suppress={s}")
    if not args.strict:
        for s in NOISY:
            cmd.append(f"--suppress={s}")
    cmd += files

    proc = subprocess.run(cmd, cwd=REPO, capture_output=True, text=True)
    findings = []
    for raw in (proc.stdout + proc.stderr).splitlines():
        m = LINE.match(raw.strip())
        if m:
            findings.append(m.groupdict())

    errors = [f for f in findings if f["sev"] == "error"]
    warnings = [f for f in findings if f["sev"] != "error"]
    if not args.quiet:
        for f in findings:
            print(f"{f['file']}:{f['line']}:{f['col']}: {f['sev']}: {f['msg']} [{f['id'] or '-'}]")
    print(f"\n{len(set(files))} file(s) checked against the unix64 (LP64) data model: "
          f"{len(errors)} error(s), {len(warnings)} warning(s)")
    if errors and not args.quiet:
        print("errors are the classes that silently corrupt memory or drop output: "
              "memleakOnRealloc, memleak, arrayIndexOutOfBounds*, wrongPrintfScanfArgNum")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
