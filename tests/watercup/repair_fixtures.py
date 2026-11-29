#!/usr/bin/env python3
"""Repair fixture lines that are split by RAW newlines inside JSON strings.

Measured problem: 10 of 2,369 fixtures carry 26 such lines. A line like

    {"func":"text_names_hermes","in":{"text":"hermes
    y"},"out":{"ret":true,...}}

is not one record but two, so the harness's json_parse rejects it, emits nothing, and the runner reports
"case count changed: 27 -> 26" -- which reads as a port defect and is not one. Same signature as the single
malformed line in w13_maintuila (a stray quote) and the extra brace in w23_aio: three shapes of the same class.

Strategy: accumulate lines until the JSON is balanced *and* parses, joining with a literal "\\n" escape, since a
newline inside a JSON string is exactly that. Nothing else is rewritten: a line that parses is left byte-identical.

Usage:
  repair_fixtures.py [--write] [--only AREA ...]
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
FX = os.path.join(HERE, "..", "fixtures")


def balanced(rec: str) -> bool:
    """True when braces/brackets balance outside string literals.
NOTE: line splitting uses split("\n"), never splitlines(). Python treats U+2028 LINE SEPARATOR and
U+2029 PARAGRAPH SEPARATOR as line breaks, so splitlines() cuts a JSON string that contains one of them in
half and the repair then writes two invalid lines. That is how w25_asyncdeleg_9f3438 lost two cases.
"""
    depth = 0
    in_str = False
    esc = False
    for ch in rec:
        if in_str:
            if esc:
                esc = False
            elif ch == "\\":
                esc = True
            elif ch == '"':
                in_str = False
            continue
        if ch == '"':
            in_str = True
        elif ch in "{[":
            depth += 1
        elif ch in "}]":
            depth -= 1
            if depth < 0:
                return False
    return depth == 0 and not in_str


def repair(lines):
    """Return (repaired_lines, n_fixed, n_unfixable)."""
    out, fixed, unfixable = [], 0, 0
    i = 0
    while i < len(lines):
        line = lines[i]
        if not line.strip():
            out.append(line)
            i += 1
            continue
        try:
            json.loads(line)
            out.append(line)
            i += 1
            continue
        except ValueError:
            pass
        # Try to heal by joining forward. A raw newline inside a string is the only way one record spans lines here.
        joined = line
        healed = None
        j = i
        while j + 1 < len(lines) and j - i < 12:
            j += 1
            joined = joined + "\\n" + lines[j]
            try:
                json.loads(joined)
                healed = (joined, j)
                break
            except ValueError:
                if not balanced(joined):
                    continue
                # balanced but unparseable: try one more line anyway (a record may end mid-string)
                continue
        if healed:
            out.append(healed[0])
            fixed += 1
            i = healed[1] + 1
        else:
            out.append(line)
            unfixable += 1
            i += 1
    return out, fixed, unfixable


def main() -> int:
    write = "--write" in sys.argv
    only = set()
    args = sys.argv[1:]
    for k, a in enumerate(args):
        if a == "--only" and k + 1 < len(args):
            only.add(args[k + 1])
    files = sorted(f for f in os.listdir(FX) if f.endswith(".jsonl"))
    total_fixed = total_bad = 0
    for f in files:
        area = f[:-6]
        if only and area not in only:
            continue
        p = os.path.join(FX, f)
        with open(p, encoding="utf-8", errors="replace") as fh:
            raw = fh.read()
        lines = raw.split("\n")
        bad = 0
        for line in lines:
            if not line.strip():
                continue
            try:
                json.loads(line)
            except ValueError:
                bad += 1
        if not bad:
            continue
        new, fixed, unfixable = repair(lines)
        total_bad += bad
        total_fixed += fixed
        print(f"{area}: {bad} bad line(s) -> {fixed} healed, {unfixable} unfixable")
        if write and fixed:
            with open(p, "w", encoding="utf-8", newline="\n") as fh:
                fh.write("\n".join(new) + "\n")
    print(f"total: {total_bad} bad line(s) across fixtures, {total_fixed} healed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
