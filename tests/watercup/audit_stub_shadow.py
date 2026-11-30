#!/usr/bin/env python3
"""No gate may link a STUB for a symbol the tree really defines.

bake stubs only symbols no shipped object defines -- but that rule had two holes, and service_manager fell through both:
its cached stub list still named sm_validate_profile_name after the real object gained that function, so the harness
called `void *sm_validate_profile_name(void) { return 0; }`. A stub returns 0 and writes nothing, so 14 of 19 cases
printed stack garbage while the oracle reported zero mismatches.

Read the LINK RECORD, not the stubs file. `.testbin/bake_all/<area>_stubs.c` keeps its text after a rebuild that no
longer uses it -- auditing that file reported acp_modes and abort_complete as shadowed when both link the real module and
emit real values ("default", "ask", ...). `_objcache/<area>.json` records the stubs that were actually linked.

  python tests/watercup/audit_stub_shadow.py
Exit 1 if any area links a stub for a defined symbol.
"""
import json
import os
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CACHE = os.path.join(REPO, ".testbin", "bake_all", "_objcache")
NM = "C:/winlibs/mingw64/bin/nm.exe"
SKIP = {"tests", "build", "node_modules", ".git", ".ccache", ".hermes", ".testbin"}


def defined_symbols() -> dict:
    out = {}
    for root in ("src", "lib"):
        for dirpath, dirs, files in os.walk(os.path.join(REPO, root)):
            dirs[:] = [d for d in dirs if d not in SKIP]
            for f in files:
                if not f.endswith(".o"):
                    continue
                p = os.path.join(dirpath, f)
                try:
                    text = subprocess.run([NM, "-g", "--defined-only", p], capture_output=True, text=True,
                                          timeout=60).stdout
                except (subprocess.SubprocessError, OSError):
                    continue
                for line in text.splitlines():
                    parts = line.split()
                    if len(parts) >= 3 and parts[-2] in ("T", "D", "B", "R", "W"):
                        out.setdefault(parts[-1], p)
    return out


def main() -> int:
    if not os.path.isdir(CACHE):
        print("no object cache yet: run a wave first")
        return 2
    defined = defined_symbols()
    print(f"indexed {len(defined)} defined symbols", flush=True)
    hits = []
    for f in sorted(os.listdir(CACHE)):
        if not f.endswith(".json"):
            continue
        try:
            rec = json.load(open(os.path.join(CACHE, f), encoding="utf-8"))
        except (OSError, ValueError):
            continue
        shadow = [s for s in (rec.get("stubs") or []) if s in defined]
        if shadow:
            hits.append((f[:-5], shadow, [os.path.relpath(defined[s], REPO) for s in shadow]))
    for area, shadow, objs in hits:
        print(f"SHADOWED {area}: links stubs for {shadow[:4]}, defined by {objs[:2]}")
    print(f"\n{len(hits)} area(s) link a stub for a symbol the tree defines")
    return 1 if hits else 0


if __name__ == "__main__":
    sys.exit(main())
