#!/usr/bin/env python3
"""Audit C sources with cppcheck and classify the findings that indicate PORT MISTRANSLATION.

Why this exists: `-Wjump-misses-init` (audit_goto_skips.py) finds initialisation skips, but it cannot see a branch
that can never be taken. cppcheck can, and the shape it reports maps almost one-to-one onto a mistranslated
condition:

  knownConditionTrueFalse  a condition is constant -- the Python source tests something the port has made constant
                           (typically a variable that is never assigned, so it is always NULL). This is exactly how
                           scheduler_delivery_flow2's dead `else if (derr)` branch was found: Python used
                           receipt.get("error"), the port had `const char *derr = NULL;` and then `(void)e;`.
  duplicateCondition       the same test twice -- a copy-paste during translation, usually a wrong variable.
  varFuncNullUB            NULL passed as the last typed argument to a variadic function -- UB, and a real crash on
                           some targets.
  shadowVariable           NOT a defect by itself, but it is the reason "the skipped variable is read in the label
                           block" is usually false: the cleanup block declares its own variable in a nested scope.

`style` is deliberately excluded: it drowns the signal. Every finding still has to be confirmed by reading the code
and comparing against the Python source -- a cppcheck hit is a CANDIDATE, exactly like a goto-skip row.

Usage:
  audit_logic_smells.py [--dirs src/gateway,src/cron] [--jobs N] [--ids id1,id2] [--out PATH]
"""
import argparse
import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
CPPCHECK = os.environ.get("CPPCHECK", r"C:\winlibs\mingw64\bin\cppcheck.exe")

# The include set that resolves this tree; mirrors bake_all_oracles.py's resolution plus the plugin/lib dirs the
# headers reach into. A missing include costs recall (cppcheck skips a file) but never invents a finding.
INCLUDES = [
    "include", "include/compat", "lib", "lib/libjson", "lib/libregex", "lib/libhash", "lib/libcrypto",
    "lib/libdb", "lib/libplugin", "lib/libskillusage", "lib/libhive", "src", "src/cli", "src/cron",
    "src/gateway", "src/hermes_cli", "src/tools", "src/agent", "src/plugins", "src/plugins/platforms",
]

WANTED = {
    "knownConditionTrueFalse": "constant condition -- a branch the Python source can reach and the port cannot",
    "duplicateCondition": "same test twice -- usually a wrong variable after copy-paste",
    "varFuncNullUB": "NULL as last typed variadic argument -- UB",
    "shadowVariable": "context only: explains 'skipped variable is read in the label block' false positives",
    "nullPointer": "NULL dereference",
    "uninitvar": "uninitialised variable",
    "memleak": "leak",
    "doubleFree": "double free",
    "invalidFree": "invalid free",
}


def c_sources(root):
    for base in root:
        for dirpath, _dirs, files in os.walk(os.path.join(REPO, base)):
            for f in files:
                if f.endswith(".c"):
                    yield os.path.join(dirpath, f)


def run(paths, jobs):
    inc = ";".join(os.path.join(REPO, i) for i in INCLUDES)
    findings = []
    batch = 40
    for start in range(0, len(paths), batch):
        chunk = paths[start:start + batch]
        cmd = [CPPCHECK, "--enable=warning", "--inline-suppr", "--quiet",
               "--template={id}\t{file}\t{line}\t{message}", f"-I{inc}", "-j", str(jobs)] + chunk
        try:
            r = subprocess.run(cmd, cwd=REPO, capture_output=True, text=True, timeout=1800)
        except subprocess.TimeoutExpired:
            continue
        for line in (r.stdout + r.stderr).splitlines():
            parts = line.split("\t")
            if len(parts) < 4:
                continue
            fid, fpath, lineno, message = parts[0], parts[1], parts[2], "\t".join(parts[3:])
            if fid not in WANTED:
                continue
            rel = os.path.relpath(fpath, REPO).replace("\\", "/")
            findings.append({"id": fid, "file": rel, "line": int(lineno) if lineno.isdigit() else 0,
                             "message": message.strip()})
    return findings


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--dirs", default="src/gateway,src/cron,src/tools")
    ap.add_argument("--jobs", type=int, default=8)
    ap.add_argument("--ids", default="")
    ap.add_argument("--out", default=os.path.join(REPO, ".testbin", "logic_smells.jsonl"))
    args = ap.parse_args()

    ids = {i.strip() for i in args.ids.split(",") if i.strip()}
    paths = sorted(c_sources(args.dirs.split(",")))
    print(f"scanning {len(paths)} file(s) from {args.dirs} with {args.jobs} job(s)", file=sys.stderr)
    found = run(paths, args.jobs)
    if ids:
        found = [f for f in found if f["id"] in ids]
    os.makedirs(os.path.dirname(args.out), exist_ok=True)
    with open(args.out, "w", encoding="utf-8", newline="\n") as fh:
        for f in found:
            fh.write(json.dumps(f) + "\n")

    by_id = {}
    for f in found:
        by_id.setdefault(f["id"], []).append(f)
    print(f"{len(found)} candidate(s) across {len({f['file'] for f in found})} file(s)", file=sys.stderr)
    for fid, rows in sorted(by_id.items(), key=lambda kv: -len(kv[1])):
        print(f"  {fid:24s} {len(rows):5d}  {WANTED.get(fid, '')}")
    print(f"worklist: {args.out}", file=sys.stderr)
    print("A row is a CANDIDATE. Confirm by reading the C against the Python source before changing anything.",
          file=sys.stderr)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
