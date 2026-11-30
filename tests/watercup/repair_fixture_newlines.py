#!/usr/bin/env python3
"""repair_fixture_newlines.py -- rejoin JSON records that were written with raw newlines inside strings.

prompt_builder.jsonl held

    {"fn":"_strip_yaml_frontmatter","case":"no-frontmatter","out":"# Title
    body
    "}

as three physical lines. Every harness reads the fixture with fgets() and `continue`s on a failed parse, so the case was
silently dropped: prompt_builder "ran" 20 of its 60 cases, update_pause_record 211 of 279, and nothing anywhere said so.
The oracle cannot see it either -- it grades the lines the harness managed to emit.

This rejoins each record greedily (accumulate lines until the buffer parses) and writes one record per line. It prints a
per-file before/after so the change is auditable, and refuses to write when the rejoin does not account for every
non-empty line.

Usage: python tests/watercup/repair_fixture_newlines.py [--write] [area ...]
"""
from __future__ import annotations

import json
import os
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FIXTURES = os.path.join(REPO, "tests", "fixtures")


def escape_in_strings(text: str) -> str:
    """Escape control characters ONLY while inside a JSON string.

    Joining the physical lines back together is not enough: the newline sits INSIDE the string (`"out":"# Title\nbody"`),
    which JSON forbids outright, so the rejoined buffer still fails to parse -- the first attempt at this reported
    0 of 20 lines rebuilt for prompt_builder. A single pass with an in-string flag fixes the bytes without touching the
    structural newlines BETWEEN records.
    """
    out = []
    in_str = False
    esc = False
    for ch in text:
        if in_str:
            if esc:
                out.append(ch)
                esc = False
                continue
            if ch == "\\":
                out.append(ch)
                esc = True
                continue
            if ch == '"':
                out.append(ch)
                in_str = False
                continue
            if ch == "\n":
                out.append("\\n")
                continue
            if ch == "\r":
                out.append("\\r")
                continue
            if ch == "\t":
                out.append("\\t")
                continue
            if ord(ch) < 0x20:
                out.append("\\u%04x" % ord(ch))
                continue
            out.append(ch)
            continue
        out.append(ch)
        if ch == '"':
            in_str = True
    return "".join(out)


def rejoin(path: str):
    """Return (records, consumed_lines, total_lines). Records are dicts; None means a record we could not rebuild."""
    text = escape_in_strings(open(path, encoding="utf-8", errors="replace").read())
    lines = text.split("\n")
    nonempty = [l for l in lines if l.strip()]
    records = []
    buf = None
    used = 0
    for line in nonempty:
        buf = line if buf is None else buf + "\n" + line
        try:
            rec = json.loads(buf)
        except Exception:
            continue
        records.append(rec)
        used += buf.count("\n") + 1
        buf = None
    return records, used, len(nonempty)


def main() -> int:
    args = sys.argv[1:]
    write = "--write" in args
    names = [a for a in args if not a.startswith("--")]
    targets = names or sorted(f[:-6] for f in os.listdir(FIXTURES) if f.endswith(".jsonl"))
    changed = 0
    for area in targets:
        path = os.path.join(FIXTURES, area + ".jsonl")
        if not os.path.isfile(path):
            continue
        bad = 0
        for line in open(path, encoding="utf-8", errors="replace"):
            line = line.strip()
            if not line:
                continue
            try:
                json.loads(line)
            except Exception:
                bad += 1
        if not bad:
            continue
        records, used, total = rejoin(path)
        if used != total:
            print(f"REFUSE {area}: rebuilt {used} of {total} non-empty lines; needs a human")
            continue
        changed += 1
        print(f"REPAIRED {area}: {bad} unparseable line(s) -> {len(records)} record(s) on one line each")
        if write:
            with open(path, "w", encoding="utf-8", newline="\n") as fh:
                for rec in records:
                    fh.write(json.dumps(rec, separators=(",", ":"), ensure_ascii=False) + "\n")
    print(f"\n{changed} fixture(s) {'repaired' if write else 'would be repaired (pass --write)'}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
