#!/usr/bin/env python3
"""parity_map.py -- where each Hermes module lives in the C tree, and whether
that is where its name says it should live.

WHY
---
The port has ~3,000 Python modules and ~4,900 C files. The only durable link
between them is the PoP comment (`@ hermes_cli/backup.py:fn`) and the mirrored
path convention (`src/hermes_cli/backup.c`). Neither is checked anywhere, so the
answer to "where is backup.py ported?" is a filesystem crawl every time.

This writes the inverse map once:

    parity/manifest.json     machine-readable, one row per Python module
    parity/MODULE_MAP.md     the same, grouped for reading

WHAT IT IS NOT
--------------
An annotated home is NOT parity. A file can carry a PoP comment on a stub; the
watercup verdict is the only thing that says two implementations agree. This
tool answers "where does the C code for this module live", and nothing else --
`verified` in the manifest is copied from the gate results and is empty when no
gate has been run.

    python tools/parity_map.py            # write both files
    python tools/parity_map.py --check    # exit 1 if a misfiled module exists
"""
import argparse
import json
import os
import re
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
QUARRY = os.environ.get("HERMES_QUARRY", r"C:\Users\eman5\hermes-agent")
SCAN = os.path.join(REPO, "live_parity_scan.json")
OUT_DIR = os.path.join(REPO, "parity")
GATES = os.path.join(REPO, "tests", "watercup", "gates")
RESULTS = os.path.join(REPO, "tests", "watercup", "build", "results.jsonl")

POP = re.compile(r"@\s+([A-Za-z0-9_./-]+\.py)\s*:\s*([A-Za-z0-9_]+)")
SKIP_DIRS = {".git", "__pycache__", ".venv", "node_modules", "build", "dist", "tests"}


def python_modules():
    """The canonical universe: what the parity scanner actually looked at."""
    try:
        with open(SCAN, encoding="utf-8") as fh:
            return sorted(json.load(fh)["modules"])
    except Exception:
        pass
    mods = []
    for root, dirs, files in os.walk(QUARRY):
        dirs[:] = [d for d in dirs if d not in SKIP_DIRS and not d.startswith(".")]
        for f in files:
            if f.endswith(".py"):
                mods.append(os.path.relpath(os.path.join(root, f), QUARRY).replace("\\", "/"))
    return sorted(mods)


def c_files():
    out = []
    for root, dirs, files in os.walk(os.path.join(REPO, "src")):
        dirs[:] = [d for d in dirs if d not in SKIP_DIRS]
        for f in files:
            if f.endswith(".c"):
                out.append(os.path.relpath(os.path.join(root, f), REPO).replace("\\", "/"))
    return out


def pop_homes(files):
    """module -> {c_file: [fn, ...]} from the PoP comments."""
    homes = {}
    for rel in files:
        try:
            with open(os.path.join(REPO, rel), encoding="utf-8", errors="replace") as fh:
                text = fh.read()
        except OSError:
            continue
        for mod, fn in POP.findall(text):
            homes.setdefault(mod, {}).setdefault(rel, []).append(fn)
    return homes


def gate_verdicts():
    """gate name -> verdict, from the last watercup run."""
    out = {}
    try:
        with open(RESULTS, encoding="utf-8") as fh:
            for line in fh:
                line = line.strip()
                if not line:
                    continue
                row = json.loads(line)
                if row.get("verdict"):
                    out[row["gate"]] = row["verdict"]
    except OSError:
        pass
    return out


def gates_for_module(mod, tiers):
    """The gates whose py_module is this module, with their last verdict."""
    stem = mod[:-3].replace("/", "_")
    found = {}
    try:
        names = os.listdir(GATES)
    except OSError:
        return found
    for name in names:
        if stem not in name:
            continue
        gj = os.path.join(GATES, name, "gate.json")
        try:
            with open(gj, encoding="utf-8") as fh:
                g = json.load(fh)
        except Exception:
            continue
        if g.get("py_module") == mod and g.get("py_fn"):
            found[g["py_fn"]] = tiers.get(name, "unrun")
    return found


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true")
    args = ap.parse_args()

    mods = python_modules()
    files = c_files()
    homes = pop_homes(files)
    tiers = gate_verdicts()

    rows = []
    for mod in mods:
        mirrored = "src/" + mod[:-3] + ".c"
        has_mirror = os.path.exists(os.path.join(REPO, mirrored))
        claimed = homes.get(mod, {})
        gates = gates_for_module(mod, tiers)
        if claimed:
            home = sorted(claimed)[0]
            if mirrored in claimed:
                # The port is in the canonical file. If ANOTHER file also claims
                # this module the ports are split, which is worth knowing and is
                # NOT a naming problem: one of the two does not belong to it.
                status = "MIRRORED" if len(claimed) == 1 else "SPLIT"
            elif has_mirror:
                # The canonical file exists and claims nothing, while the port
                # lives elsewhere. Two files for one module: a real duplicate
                # home. Merging is only safe when the other file is not itself
                # some module's canonical home -- flux3_video_tool.c correctly
                # lives at tools/flux3_video_tool.c, so its single stream-monitor
                # function does not make that file misfiled.
                status = "SPLIT"
            else:
                status = "HOMELESS"       # no file at the mirrored path: rename
        else:
            home = None
            status = "NO_POP"
        if has_mirror and not claimed:
            status = "EMPTY_MIRROR"       # a C file exists but claims nothing
        rows.append({
            "python": mod,
            "mirrored_path": mirrored,
            "has_mirrored_file": has_mirror,
            "annotated_home": home,
            "all_annotated_homes": sorted(claimed),
            "status": status,
            "gates": gates,
            "verified": sorted(f for f, v in gates.items() if v == "MATCH"),
        })

    os.makedirs(OUT_DIR, exist_ok=True)
    # Only the rows that NEED attention are written out: a MIRRORED row says
    # nothing you cannot see with `ls`, and 2,280 of them made this file too
    # large to commit or even to scan (the gateway refuses >1MB). The counts are
    # kept so a reader can see what was omitted and why.
    interesting = [r for r in rows if r["status"] != "MIRRORED" or r["verified"]]
    counts = {}
    for r in rows:
        counts[r["status"]] = counts.get(r["status"], 0) + 1
    with open(os.path.join(OUT_DIR, "manifest.json"), "w", encoding="utf-8", newline="\n") as fh:
        json.dump({"python_modules": len(mods), "c_files": len(files),
                   "status_counts": counts, "note":
                   "MIRRORED rows are omitted; their home is the mirrored path.",
                   "rows": interesting}, fh, indent=1)
        fh.write("\n")

    by = {}
    for r in rows:
        by.setdefault(r["status"], []).append(r)

    lines = ["# Module map: Hermes (Python) -> Slermes (C)", "",
             "Generated by `python tools/parity_map.py`. Regenerate, do not edit.", "",
             "An **annotated home** is where the PoP comment says the port lives. It is",
             "not parity: a comment can sit on a stub. The `verified` column is the only",
             "one that means two implementations agree, and it is empty until a watercup",
             "gate says MATCH.", "",
             "| status | modules | meaning |", "|---|---|---|",
             "| MIRRORED | %d | PoP home == `src/<same path>.c` |" % len(by.get("MIRRORED", [])),
             "| HOMELESS | %d | ported elsewhere, no file at the mirrored path (rename) |" % len(by.get("HOMELESS", [])),
             "| SPLIT | %d | ported in 2+ files (move code, not a rename) |" % len(by.get("SPLIT", [])),
             "| EMPTY_MIRROR | %d | a C file exists at the mirrored path and claims nothing |" % len(by.get("EMPTY_MIRROR", [])),
             "| NO_POP | %d | no PoP claim anywhere in src/ |" % len(by.get("NO_POP", [])),
             "", "## Not at their mirrored path", ""]
    for r in (by.get("HOMELESS", []) + by.get("SPLIT", []))[:400]:
        others = ", ".join(r["all_annotated_homes"])
        lines.append("- `%s` -> expected `%s`, annotated in `%s`"
                     % (r["python"], r["mirrored_path"], others))

    lines += ["", "## Verified by a gate", ""]
    verified = [r for r in rows if r["verified"]]
    if not verified:
        lines.append("_none: no gate has returned MATCH for these modules yet_")
    for r in verified[:400]:
        lines.append("- `%s` — %s: %s" % (r["python"], r["annotated_home"], ", ".join(r["verified"])))

    with open(os.path.join(OUT_DIR, "MODULE_MAP.md"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(lines) + "\n")

    print("modules %d | C files %d" % (len(mods), len(files)))
    for status in ("MIRRORED", "SPLIT", "HOMELESS", "EMPTY_MIRROR", "NO_POP"):
        print("  %-13s %d" % (status, len(by.get(status, []))))
    print("written: parity/manifest.json, parity/MODULE_MAP.md")

    if args.check and by.get("HOMELESS"):
        print("\nHOMELESS modules exist -- rename them before claiming the tree matches.")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
