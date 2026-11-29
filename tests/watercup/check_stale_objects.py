#!/usr/bin/env python3
"""Report objects that are older than a header they (transitively) include.

Why: changing `lib/libjson/json.h` (adding str_len to json_t) left `src/agent/lsp/client.o` dated two days earlier.
Every harness that linked it read a struct layout the object had never been compiled against, and the result was an
access violation reported as BUILD_FAIL -- a measuring-device failure wearing the costume of a broken port. The
Makefile's header tracking did not catch it.

A stale object cannot be detected by mtime alone (an object older than its source is the normal case). This follows
the `#include "..."` graph from each .c, resolves project headers under include/, lib/ and src/, and compares the
object against the NEWEST header in that closure.

Usage:
  check_stale_objects.py [--limit N] [--quiet]
Exit code 1 when any stale object is found, so it can gate a push.
"""
import argparse
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
ROOTS = ("include", "lib", "src")
SKIP_DIRS = {".git", ".testbin", "build", "node_modules", "__pycache__"}


def project_files():
    """Every .c and .h in the tree, indexed by basename."""
    by_name = {}
    for root in ROOTS:
        for dirpath, dirs, files in os.walk(os.path.join(REPO, root)):
            dirs[:] = [d for d in dirs if d not in SKIP_DIRS]
            for f in files:
                if f.endswith((".c", ".h")):
                    by_name.setdefault(f, []).append(os.path.join(dirpath, f))
    return by_name


def includes_of(path):
    """Local `#include "..."` targets of a file (system includes are irrelevant to staleness here)."""
    out = []
    try:
        with open(path, encoding="utf-8", errors="replace") as fh:
            for line in fh:
                s = line.lstrip()
                if not s.startswith("#"):
                    continue
                s = s[1:].lstrip()
                if not s.startswith("include"):
                    continue
                s = s[7:].lstrip()
                if s[:1] != '"':
                    continue
                end = s.find('"', 1)
                if end > 0:
                    out.append(s[1:end])
    except OSError:
        pass
    return out


def header_closure(start, by_name, cache, seen=None):
    """Newest mtime among the project headers reachable from `start`."""
    if start in cache:
        return cache[start]
    if seen is None:
        seen = set()
    if start in seen:
        return 0.0
    seen.add(start)
    newest = 0.0
    for inc in includes_of(start):
        base = os.path.basename(inc)
        cands = by_name.get(base, [])
        if not cands:
            continue
        # Prefer an exact path suffix match, else the first candidate.
        pick = next((c for c in cands if c.replace("\\", "/").endswith(inc.replace("\\", "/"))), cands[0])
        try:
            newest = max(newest, os.path.getmtime(pick))
        except OSError:
            pass
        if pick.endswith(".h"):
            newest = max(newest, header_closure(pick, by_name, cache, seen))
    cache[start] = newest
    return newest


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--limit", type=int, default=0)
    ap.add_argument("--quiet", action="store_true")
    args = ap.parse_args()

    by_name = project_files()
    cache = {}
    stale = []
    checked = 0
    for name, paths in by_name.items():
        if not name.endswith(".c"):
            continue
        for src in paths:
            obj = src[:-2] + ".o"
            if not os.path.isfile(obj):
                continue
            checked += 1
            newest = header_closure(src, by_name, cache)
            if newest and os.path.getmtime(obj) < newest:
                stale.append((obj, os.path.getmtime(obj), newest))
    stale.sort(key=lambda t: t[0])
    if not args.quiet:
        print(f"checked {checked} object(s) with sources; {len(stale)} older than an included header")
        for obj, ot, ht in (stale[:args.limit] if args.limit else stale):
            print(f"  STALE {os.path.relpath(obj, REPO)}  obj={ot:.0f} header={ht:.0f}")
        if stale:
            print("\nAn object older than a header it includes was compiled against a layout that no longer exists.\n"
                  "Rebuild it (or the tree) before trusting any gate that links it.")
    return 1 if stale else 0


if __name__ == "__main__":
    raise SystemExit(main())
