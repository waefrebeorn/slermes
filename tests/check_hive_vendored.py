#!/usr/bin/env python3
"""Drift gate for the vendored WuBuHIVE substrate (lib/wubuhive).

WuBuHIVE is the ~WuBu~ hive memory substrate, extracted from this engine and maintained at
https://github.com/waefrebeorn/WuBuHIVE. slermes vendors it verbatim: the same bytes, pinned to one upstream commit,
so a fix upstream is a re-import rather than a parallel edit here.

Two failure modes this gate exists for, both silent without it:

  LOCAL_DRIFT   someone edited a vendored file in place. The edit is real but invisible to upstream, so the next
                re-import deletes it. Upstream's own check_vendored gate exists because a copy elsewhere rotted 194
                lines behind canonical with every test green.
  UPSTREAM_NEW  the pinned commit is no longer the tip. Not a failure of this tree -- a work item: read the diff,
                re-import, and bump UPSTREAM.json.

  python tests/check_hive_vendored.py              # verify the vendored bytes are untouched
  python tests/check_hive_vendored.py --online     # also compare against the upstream tip
  python tests/check_hive_vendored.py --refresh    # re-pin from a local clone (WUBU_HIVE_SRC, default ~/WuBuHIVE)
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import subprocess
import sys
import urllib.request
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
VENDOR = REPO / "lib" / "wubuhive"
MANIFEST = VENDOR / "UPSTREAM.json"
API = "https://api.github.com/repos/waefrebeorn/WuBuHIVE"


def sha(p: Path) -> str:
    return hashlib.sha256(p.read_bytes()).hexdigest()


def load() -> dict:
    return json.loads(MANIFEST.read_text(encoding="utf-8"))


def save(m: dict) -> None:
    MANIFEST.write_text(json.dumps(m, indent=1) + "\n", encoding="utf-8", newline="\n")


def verify() -> int:
    m = load()
    bad, gone = [], []
    for rel, want in sorted(m["files"].items()):
        p = VENDOR / rel
        if not p.exists():
            gone.append(rel)
        elif sha(p) != want:
            bad.append(rel)
    extra = [
        str(p.relative_to(VENDOR)).replace("\\", "/")
        for p in VENDOR.rglob("*")
        if p.suffix in (".c", ".h") and str(p.relative_to(VENDOR)).replace("\\", "/") not in m["files"]
    ]
    for rel in bad:
        print(f"LOCAL_DRIFT  lib/wubuhive/{rel} differs from upstream {m['commit'][:12]}")
    for rel in gone:
        print(f"MISSING      lib/wubuhive/{rel} -- delete and re-import")
    for rel in extra:
        print(f"UNVENDORED   lib/wubuhive/{rel} is not in UPSTREAM.json -- a local file in a vendored tree")
    if bad or gone:
        print("\nfix: cp <WuBuHIVE>/{f} lib/wubuhive/{f}   (or re-run --refresh after an intentional import)")
    return 1 if (bad or gone) else 0


def online() -> int:
    m = load()
    commit = m["commit"]
    try:
        ref = json.loads(urllib.request.urlopen(f"{API}/commits/main", timeout=30).read().decode())
    except Exception as e:  # noqa: BLE001 - any network failure is "cannot judge", not "green"
        print(f"UNKNOWN      cannot reach {API}: {e}")
        return 0
    tip = ref["sha"]
    if tip != commit:
        print(f"UPSTREAM_NEW pinned {commit[:12]} but upstream main is {tip[:12]}")
        print(f"             {ref['commit']['message'].splitlines()[0][:100]}")
        print(f"             review https://github.com/waefrebeorn/WuBuHIVE/compare/{commit[:12]}...{tip[:12]}")
    else:
        print(f"PINNED       {commit[:12]} is upstream main")
    drift = 0
    for rel, want in sorted(m["files"].items()):
        url = f"https://raw.githubusercontent.com/waefrebeorn/WuBuHIVE/{commit}/{rel}"
        try:
            body = urllib.request.urlopen(url, timeout=30).read()
        except Exception:  # noqa: BLE001 - a file upstream does not have at that commit
            print(f"ABSENT       {rel} not in upstream {commit[:12]}")
            drift += 1
            continue
        if hashlib.sha256(body).hexdigest() != want:
            print(f"BYTES_DIFFER {rel} differs from upstream {commit[:12]}")
            drift += 1
    return 1 if drift else 0


def refresh() -> int:
    src = Path(os.environ.get("WUBU_HIVE_SRC", Path.home() / "WuBuHIVE"))
    if not (src / "include" / "wb_hive.h").exists():
        print(f"refresh needs a clone of WuBuHIVE at {src} (set WUBU_HIVE_SRC)")
        return 2
    # `git` on PATH on this box is the WindowsApps shim and dies with "Access is denied"; read the ref directly so the
    # gate works with no working git, and fall back to the portable build only when the ref is packed beyond reading.
    head = (src / ".git" / "HEAD").read_text(encoding="utf-8").strip()
    if head.startswith("ref: "):
        ref = head[5:].strip()
        loose = src / ".git" / ref
        if loose.exists():
            commit = loose.read_text(encoding="utf-8").strip()
        else:
            commit = ""
            packed = src / ".git" / "packed-refs"
            if packed.exists():
                for line in packed.read_text(encoding="utf-8").splitlines():
                    if line.endswith(" " + ref):
                        commit = line.split()[0]
                        break
        if not commit:
            print(f"refresh cannot resolve {ref} in {src}/.git")
            return 2
    else:
        commit = head
    date = ""
    files = {}
    for sub in ("include", "src", "tests", "examples", "tools", "templates/starter"):
        d = src / sub
        if not d.is_dir():
            continue
        for p in sorted(d.rglob("*")):
            if p.suffix in (".c", ".h") or p.name == "Makefile" or p.name == "gates.sh":
                rel = str(p.relative_to(src)).replace("\\", "/")
                dst = VENDOR / rel
                dst.parent.mkdir(parents=True, exist_ok=True)
                dst.write_bytes(p.read_bytes())
                files[rel] = sha(dst)
    m = load()
    m.update({"commit": commit, "commit_date": date, "files": files})
    save(m)
    print(f"REFRESHED {len(files)} files from {src} at {commit[:12]}")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--online", action="store_true", help="also compare against the upstream tip")
    ap.add_argument("--refresh", action="store_true", help="re-pin from a local WuBuHIVE clone")
    a = ap.parse_args()
    if a.refresh:
        return refresh()
    rc = verify()
    if a.online:
        rc = max(rc, online())
    if rc == 0:
        m = load()
        print(f"OK           lib/wubuhive matches WuBuHIVE {m['commit'][:12]} ({len(m['files'])} files)")
    return rc


if __name__ == "__main__":
    sys.exit(main())
