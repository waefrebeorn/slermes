#!/usr/bin/env python3
"""Mark the areas whose Python is not in the reference, so the census stops calling them NOORACLE.

`tests/audit_phantom_pop.py` already knows, for every `PoP: <c_symbol> @ <module>.py:<python_symbol>` comment,
whether the cited module still exists (`--json` gives the rows). This turns that into a per-area badge.

An area is marked DEAD_REFERENCE when
  * it is not already measured (no .expected, or the expected is not graded green), and
  * at least one source file whose name matches the area carries PoP comments, and
  * EVERY one of those comments cites a module that is absent from the reference.

That is deliberately conservative: one surviving citation leaves the area NOORACLE, because then there IS
something to grade and the missing step is a fixture/oracle, not a deletion.

Markers live in .testbin/dead_reference/<area> and carry the reason. `tools/areas.c` reads the directory and
badges the area DEAD_REFERENCE. .testbin is gitignored, so run this after a fresh clone:

    python tests/audit_phantom_pop.py --json /tmp/pop.json
    python tests/mark_dead_reference.py --pop /tmp/pop.json
"""
import argparse
import json
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC = ROOT / "src"


def area_names() -> list[str]:
    names = []
    for h in (ROOT / "tests").glob("t_port_*.c"):
        names.append(h.name[len("t_port_"):-len(".c")])
    return names


def sources_for(area: str) -> list[pathlib.Path]:
    """Source files whose stem mentions the area (apply_layout_tool -> src/tools/apply_layout_tool.c)."""
    hits = [p for p in SRC.rglob("*.c") if area in p.stem]
    if not hits:
        # fall back to a looser match on the longest distinctive word
        words = [w for w in area.split("_") if len(w) > 4]
        hits = [p for p in SRC.rglob("*.c") if any(w in p.stem for w in words)]
    return hits


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--pop", required=True, help="audit_phantom_pop.py --json output")
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args()

    rows = json.loads(pathlib.Path(args.pop).read_text(encoding="utf-8"))
    by_file: dict[str, list[dict]] = {}
    for r in rows:
        by_file.setdefault(pathlib.PureWindowsPath(r["c_file"]).as_posix(), []).append(r)

    out = ROOT / ".testbin" / "dead_reference"
    marked = []
    for area in sorted(area_names()):
        expected = ROOT / ".testbin" / "expected" / f"{area}.expected"
        if expected.exists():
            continue  # already measured or recorded; not our business
        files = [f.relative_to(ROOT).as_posix() for f in sources_for(area)]
        cites = [row for f in files for row in by_file.get(f, [])]
        if not cites:
            continue
        missing = [c for c in cites if c["status"] == "MODULE_GONE"]
        if len(missing) != len(cites):
            continue
        reason = (f"{len(cites)} PoP comment(s) cite modules that are absent from the reference: "
                  + ", ".join(sorted({c['module'] for c in missing}))[:200])
        marked.append(area)
        if not args.dry_run:
            out.mkdir(parents=True, exist_ok=True)
            (out / area).write_text(reason + chr(10), encoding="utf-8")

    for a in marked:
        print(f"DEAD_REFERENCE {a}")
    print(f"marked {len(marked)} area(s); markers in {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
