#!/usr/bin/env python3
"""Detect objects that do not match their source, by CONTENT rather than mtime.

`make` decides staleness from mtime, so an object whose mtime is newer than its `.c` is never rebuilt -- even when the
source changed underneath it (a restored copy, an edited file with a preserved timestamp, a checkout that rewrote
content, a build done from a different revision). tests/watercup/check_stale_objects.py cannot see this either: it only
compares objects against the HEADERS they include.

That combination produced a harness that segfaulted on every run (anon_auth, rc=0xC0000005) with correct source: a
probe compiled straight from the .c returned the right answer, while the tree object crashed.

How it works: a snapshot records (source sha256, object sha256) per compiled pair. `--check` re-hashes the sources and
reports any source whose content changed while its object did not -- a stale object that `make` will skip.

  python tests/watercup/object_manifest.py --snapshot     # after a known-good full build
  python tests/watercup/object_manifest.py --check        # before trusting a gate wave

Exit code 1 if any stale object is found, so it can gate a pipeline run.
"""
import argparse
import hashlib
import json
import os
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
MANIFEST = os.path.join(REPO, ".testbin", "object_manifest.json")
SKIP_DIRS = {".git", ".testbin", "node_modules", "build", "dist", "vendor", ".ccache", ".hermes"}


def sha(path, buf=1 << 20):
    h = hashlib.sha256()
    with open(path, "rb") as fh:
        while True:
            chunk = fh.read(buf)
            if not chunk:
                break
            h.update(chunk)
    return h.hexdigest()


def pairs():
    """Every (source, object) pair under src/ and lib/."""
    out = []
    for root in ("src", "lib"):
        base = os.path.join(REPO, root)
        for dirpath, dirs, files in os.walk(base):
            dirs[:] = [d for d in dirs if d not in SKIP_DIRS]
            for f in files:
                if not f.endswith(".c"):
                    continue
                src = os.path.join(dirpath, f)
                obj = src[:-2] + ".o"
                if os.path.isfile(obj):
                    out.append((src, obj))
    return out


def snapshot():
    data = {}
    for src, obj in pairs():
        data[os.path.relpath(src, REPO)] = {"src": sha(src), "obj": sha(obj)}
    os.makedirs(os.path.dirname(MANIFEST), exist_ok=True)
    with open(MANIFEST, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(data, fh, indent=0, sort_keys=True)
    print(f"snapshot: {len(data)} source/object pairs -> {os.path.relpath(MANIFEST, REPO)}")
    return 0


def check():
    if not os.path.isfile(MANIFEST):
        print("no snapshot yet: run --snapshot after a known-good build")
        return 2
    data = json.load(open(MANIFEST, encoding="utf-8"))
    stale, missing, new = [], [], []
    for rel, rec in data.items():
        src = os.path.join(REPO, rel)
        obj = src[:-2] + ".o"
        if not os.path.isfile(src) or not os.path.isfile(obj):
            missing.append(rel)
            continue
        if sha(src) != rec["src"] and sha(obj) == rec["obj"]:
            stale.append(rel)
        elif sha(obj) != rec["obj"]:
            new.append(rel)
    for rel in stale:
        print(f"STALE OBJECT {rel}: source content changed, object did not (make will skip it)")
    for rel in missing:
        print(f"MISSING {rel}")
    print(f"checked {len(data)}: {len(stale)} stale, {len(new)} rebuilt since snapshot, {len(missing)} missing")
    return 1 if stale else 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--snapshot", action="store_true")
    ap.add_argument("--check", action="store_true")
    args = ap.parse_args()
    if args.snapshot:
        return snapshot()
    if args.check:
        return check()
    ap.print_help()
    return 2


if __name__ == "__main__":
    sys.exit(main())
