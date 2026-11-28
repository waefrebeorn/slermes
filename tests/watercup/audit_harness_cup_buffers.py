#!/usr/bin/env python3
"""audit_harness_cup_buffers.py -- find water-cup harnesses whose cup value can be truncated.

A harness that formats its result into a fixed buffer and then hashes that buffer with WCUP_VALSTR
compares only as many characters as fit. When the produced string is longer, the C cup is a hash of a
PREFIX while the Python twin hashes the whole value: a gate that can never pass, reporting a "mismatch"
that has nothing to do with the port.

Measured example that motivated this: port__hermes_cli_focus_view_py__format_focus_status formatted a
~100-character message through `char buf[32]`, so 69 characters were silently dropped. The C text was
byte-identical to LIVE Python the entire time.

This audit does NOT claim every small buffer is broken -- most values are booleans or short integers and
fit easily. It reports:

  AT_RISK   value is formatted with "%s" from a pointer/unknown length into a buffer < 256 B
  EXEMPT    buffer is written with a numeric/hex format ("%d", "%zu", "%.17g", ...), bounded by type
  UNKNOWN   the value expression is not a plain %s, so the audit cannot judge it

Usage:
  python tests/watercup/audit_harness_cup_buffers.py            # summary + worst offenders
  python tests/watercup/audit_harness_cup_buffers.py --list     # one gate name per line
"""
from __future__ import annotations

import argparse
import collections
import os
import re

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
GATES = os.path.join(REPO, "tests", "watercup", "gates")

DECL = re.compile(r"char\s+(\w+)\s*\[\s*(\d+)\s*\]")
SNPRINTF = re.compile(r'snprintf\s*\(\s*(\w+)\s*,\s*(?:sizeof\s*)?[^,]+,\s*"([^"]*)"')
BOUNDED = ("%d", "%i", "%u", "%ld", "%lld", "%zu", "%zd", "%x", "%X", "%o", "%c",
           "%f", "%g", "%e", "%02x", "%02X", "%016", "%016llx")
SAFE_MIN = 256


def classify(text: str) -> tuple[str, int | None, str]:
    """-> (verdict, buffer_size, buffer_name)"""
    sizes = {name: int(size) for name, size in DECL.findall(text)}
    hashed = set(re.findall(r"WCUP_VALSTR\s*\(\s*(\w+)\s*\)", text))
    if not hashed:
        return "UNKNOWN", None, ""
    worst = None
    for name in hashed:
        size = sizes.get(name)
        if size is None or size >= SAFE_MIN:
            continue
        if worst is None or size < worst[1]:
            worst = (name, size)
    if worst is None:
        return "EXEMPT", None, ""

    name, size = worst
    fmts = [f for target, f in SNPRINTF.findall(text) if target == name]
    if not fmts:
        # value reaches the hasher without an intermediate snprintf (direct pointer or memcpy)
        return "AT_RISK", size, name
    if any(f.strip() == "%s" for f in fmts):
        return "AT_RISK", size, name
    if all(any(b in f for b in BOUNDED) for f in fmts):
        return "EXEMPT", size, name
    return "UNKNOWN", size, name


VALSTR = re.compile(r"WCUP_VALSTR\s*\(([^;]*?)\)\s*;")


def literal_cup_harnesses() -> list[tuple[str, int]]:
    """Harnesses whose every cup is a string or integer LITERAL.

    Such a harness decides the answer itself and emits a label; no fixture can change the cup, so the
    gate reports NON-DISCRIMINATING forever while looking like a parity test. Measured example:
    contextcompressor_strip_handoff emits WCUP_VALSTR("none") / ("0") / ("<unchanged>") -- one constant
    cup for all five fixtures, while live Python varied on every one.

    A few functions genuinely return a constant, so this is a shortlist for inspection, not a verdict.
    """

    def is_literal(arg: str) -> bool:
        arg = arg.strip()
        return (len(arg) >= 2 and arg.startswith('"') and arg.endswith('"')) or re.fullmatch(r"-?\d+", arg) is not None

    out: list[tuple[str, int]] = []
    for name in sorted(os.listdir(GATES)):
        path = os.path.join(GATES, name, "harness.c")
        if not os.path.isfile(path):
            continue
        try:
            text = open(path, encoding="utf-8", errors="replace").read()
        except OSError:
            continue
        args = VALSTR.findall(text)
        if args and all(is_literal(a) for a in args):
            out.append((name, len(args)))
    return out


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--list", action="store_true", help="print one gate name per line")
    args = ap.parse_args()

    verdicts = collections.Counter()
    at_risk: list[tuple[int, str, str]] = []
    scanned = 0
    for name in sorted(os.listdir(GATES)):
        path = os.path.join(GATES, name, "harness.c")
        if not os.path.isfile(path):
            continue
        scanned += 1
        try:
            text = open(path, encoding="utf-8", errors="replace").read()
        except OSError:
            continue
        verdict, size, buf = classify(text)
        verdicts[verdict] += 1
        if verdict == "AT_RISK":
            at_risk.append((size, name, buf))

    at_risk.sort()
    if args.list:
        for _, name, _ in at_risk:
            print(name)
        return 0

    print(f"harnesses scanned: {scanned}")
    for key in ("AT_RISK", "UNKNOWN", "EXEMPT"):
        print(f"  {key:8s} {verdicts[key]}")
    print(f"\nAT_RISK harnesses hash a value through a buffer smaller than {SAFE_MIN} B.")
    print("A value longer than its buffer is compared as a PREFIX -- a gate that cannot pass.")
    print("EXPOSURE ONLY. This tool does not know what the port will return, and a probe of the three")
    print("smallest cases found NO truncation: char mb[2] holding a '0'/'1' flag, char v[8] holding")
    print('"False", and char v[4] holding "%d" of a 0/1 boolean are all safe by construction.')
    print("The only CONFIRMED case so far is focus_view (buf[32] on a ~100-char message). Treat this")
    print("list as 'check these first', never as a count of broken gates.\n")
    print("smallest buffers first:")
    for size, name, buf in at_risk[:15]:
        print(f"  {size:4d} B  {name}  ({buf})")
    if len(at_risk) > 15:
        print(f"  ... {len(at_risk) - 15} more (use --list)")

    lit = literal_cup_harnesses()
    print(f"\nharnesses whose every cup is a LITERAL: {len(lit)}")
    print("These decide the answer themselves and emit a label, so no fixture can change the cup --")
    print("they report NON-DISCRIMINATING forever while looking like a parity test. Shortlist for")
    print("inspection: a few functions really do return a constant.")
    for name, count in lit[:10]:
        print(f"  {name}  ({count} cups)")
    if len(lit) > 10:
        print(f"  ... {len(lit) - 10} more")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
