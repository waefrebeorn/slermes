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
import re
import subprocess
import sys


def _records(payload) -> list:
    """Split on the record terminator ONLY. str.splitlines() also splits on U+2028, U+2029, \x0b, \x0c, \x1c-\x1e and
    \x85, all legal unescaped inside a JSON string. A fixture case named "line-separator-2028" carries one on purpose;
    splitlines() cuts it in half and the tool reports records that were never missing."""
    text = payload.decode("utf-8", "replace") if isinstance(payload, (bytes, bytearray)) else payload
    return [ln[:-1] if ln.endswith("\r") else ln for ln in text.split("\n")]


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
        for line in _records(r.stdout + r.stderr):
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


# ---------------------------------------------------------------------------------------------------------------
# Pre-classification. cppcheck ids on a ported tree are dominated by ownership transfers: 88 of 102 `memleak` rows
# were the function handing the buffer back. Reading 172 rows to find 8 real ones is the wrong order of work, so each
# row is annotated and the reading pass starts from the REAL? set only.
# ---------------------------------------------------------------------------------------------------------------
_SRC_CACHE: dict[str, list[str]] = {}


def _lines(rel: str) -> list[str]:
    if rel not in _SRC_CACHE:
        try:
            with open(os.path.join(REPO, *rel.split("/")), encoding="utf-8", errors="replace") as fh:
                _SRC_CACHE[rel] = fh.read().splitlines()
        except OSError:
            _SRC_CACHE[rel] = []
    return _SRC_CACHE[rel]


def _function_body(rel: str, line: int) -> str:
    lines = _lines(rel)
    if not lines:
        return ""
    ln = min(line, len(lines)) - 1
    start = 0
    for i in range(ln, -1, -1):
        s = lines[i]
        if re.match(r"^[A-Za-z_][\w \*]*\**[A-Za-z_]\w*\s*\(", s) and s.rstrip().endswith(("{", "")):
            start = i
            break
    return "\n".join(lines[start:start + 160])


def _var_of(msg: str) -> str:
    m = re.search(r"'([^']+)'", msg)
    if m:
        return m.group(1)
    return (msg.split(":")[-1].strip().split() or [""])[0].strip("`'\".,")


def classify(f: dict) -> None:
    body = _function_body(f["file"], f["line"])
    if not body:
        return
    var = _var_of(f["message"])
    if not var:
        return
    v = re.escape(var)
    freed = re.search(r"\bfree\s*\(\s*" + v + r"\s*\)", body) is not None
    returned = re.search(r"\breturn\s+" + v + r"\b", body) is not None
    out_param = re.search(r"\*\s*\w+\s*=\s*" + v + r"\b", body) is not None
    assigned = re.search(r"(^|[^\w>.])\**" + v + r"\s*(\[[^\]]*\])?\s*(=|[+-]=(?!=))", body, re.M) is not None
    addr = re.search(r"&\s*" + v + r"\b", body) is not None
    if f["id"] == "memleak":
        if returned or out_param:
            f["klass"], f["why"] = "transferred", "pointer handed back to the caller"
        elif freed:
            f["klass"], f["why"] = "branch-free", "freed on another branch of the same function"
        else:
            f["klass"], f["why"] = "REAL?", "never freed, never returned"
    elif f["id"] == "doubleFree":
        n = len(re.findall(r"\bfree\s*\(\s*" + v + r"\s*\)", body))
        if n < 2:
            f["klass"], f["why"] = "unconfirmed", "only one textual free in this function"
        elif re.search(r"\b" + v + r"\s*=\s*[^=]", body):
            f["klass"], f["why"] = "reassigned", "pointer reassigned between frees (cppcheck conflates pointees)"
        else:
            f["klass"], f["why"] = "REAL?", "freed twice with no reassignment in between"
    elif f["id"] == "uninitvar":
        if assigned:
            f["klass"], f["why"] = "assigned", "written in this function"
        elif addr:
            f["klass"], f["why"] = "addr", "address passed to a callee that fills it"
        else:
            f["klass"], f["why"] = "REAL?", "never written before use"


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--dirs", default="src/gateway,src/cron,src/tools")
    ap.add_argument("--jobs", type=int, default=8)
    ap.add_argument("--ids", default="")
    ap.add_argument("--out", default=os.path.join(REPO, ".testbin", "logic_smells.jsonl"))
    ap.add_argument("--reclassify", action="store_true",
                    help="annotate an existing worklist instead of re-running cppcheck")
    args = ap.parse_args()

    if args.reclassify:
        with open(args.out, encoding="utf-8") as fh:
            found = [json.loads(l) for l in fh if l.strip()]
        for f in found:
            classify(f)
        with open(args.out, "w", encoding="utf-8", newline="\n") as fh:
            for f in found:
                fh.write(json.dumps(f) + "\n")
        real = [f for f in found if f.get("klass") == "REAL?"]
        print(f"{len(found)} row(s) reclassified, {len(real)} REAL?")
        by = {}
        for f in found:
            by.setdefault((f["id"], f.get("klass")), 0)
            by[(f["id"], f.get("klass"))] += 1
        for (i, k), n in sorted(by.items()):
            print(f"  {i:14s} {k:12s} {n:4d}")
        return 0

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
