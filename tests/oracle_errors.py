#!/usr/bin/env python3
"""Oracle for the `errors` area: agent/errors.py domain exception classes vs the C port's codes.

The harness (tests/t_port_errors.c) emits one line per domain error with the canonical name and the tag of
the Python base class it derives from. This reads the reference file with the ast module, so a class the
reference gains or loses shows up as a mismatch instead of being silently absent from both sides -- which is
exactly what had happened: the harness emitted two classes while agent/errors.py defined three.
"""
import ast
import json
import sys
from pathlib import Path
import os

REF = Path(os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), "agent/errors.py"))
# The harness's own tag mapping, mirrored here so the comparison is about the classes, not the encoding.
BASE_TAGS = {"Exception": 0, "RuntimeError": 1, "ValueError": 2}


def reference_classes():
    tree = ast.parse(REF.read_text(encoding="utf-8"), filename=str(REF))
    out = []
    for node in tree.body:
        if not isinstance(node, ast.ClassDef):
            continue
        if not node.name.endswith("Error"):
            continue
        bases = []
        for b in node.bases:
            if isinstance(b, ast.Name):
                bases.append(b.id)
            elif isinstance(b, ast.Attribute):
                bases.append(b.attr)
        base = bases[0] if bases else ""
        if base not in BASE_TAGS:
            continue
        out.append((node.name, BASE_TAGS[base]))
    return out


def main() -> int:
    want = reference_classes()
    if not want:
        print(f"MISMATCH errors: no domain classes found in {REF}", file=sys.stderr)
        return 1

    got = []
    for line in sys.stdin.read().splitlines():
        line = line.strip()
        if not line:
            continue
        try:
            got.append(json.loads(line))
        except json.JSONDecodeError as exc:
            print(f"MISMATCH errors: unparseable harness line {line!r} ({exc})", file=sys.stderr)
            return 1

    mism = 0
    seen = {}
    for row in got:
        seen[row.get("name")] = row.get("base")

    for name, tag in want:
        if name not in seen:
            mism += 1
            print(f"MISMATCH errors: reference defines {name} (base tag {tag}), port emits no such code",
                  file=sys.stderr)
            continue
        if seen[name] != tag:
            mism += 1
            print(f"MISMATCH errors: {name} base tag got={seen[name]!r} want={tag} "
                  f"(reference derives from {[k for k, v in BASE_TAGS.items() if v == tag][0]})",
                  file=sys.stderr)

    extra = [n for n in seen if n not in dict(want)]
    for name in extra:
        mism += 1
        print(f"MISMATCH errors: port emits {name}, which agent/errors.py no longer defines",
              file=sys.stderr)

    graded = len(want)
    print(f"ORACLE errors: {graded} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
