#!/usr/bin/env python3
"""Find 'descriptive printf' stubs: C functions that print a DESCRIPTION of Python's behaviour.

Why this exists: src/agent/error_classifier.c shipped seven functions whose entire body was a printf naming
the Python algorithm (\"-> provider patterns -> status+message -> ...\") followed by return 0. Each carried a
PoP annotation, so a grep counted them as ported, and watercup gates compared the printf against real Python
behaviour and reported the result as coverage. Fourteen gate files were scoring nothing.

The distinguishing signal is NOT \"contains printf\" -- plenty of real ports print. It is a printf whose format
string describes an algorithm or an action rather than a value:
    printf(\"project parser attached (create/list/show/update/remove/switch/attach-board)\\n\");
    printf(\"%s (8-step priority: provider patterns -> status+message -> ...)\", reason, ...);
Those strings are sentences about the port, written for a reader, never consumed by anything.

Combined with a one-string signature (const char *arg), which cannot carry the typed arguments the Python
function takes, this finds stubs that would otherwise read as parity.

Exit code is always 0: this is a census, not a gate. Read the list, verify each hit by eye, then relabel the
gates that bind to it (a heuristic hit is not proof -- the error_classifier ones were confirmed by reading).

Usage: python tests/watercup/audit_descriptive_printf_stubs.py [--list]
"""
from __future__ import annotations

import os
import re
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

SIG = re.compile(
    r"^(int|void|char \*)\s+([A-Za-z_][A-Za-z0-9_]*)\s*\(\s*(?:const\s+)?char\s*\*\s*arg\s*\)\s*\{",
    re.M,
)
# a printf whose format string talks ABOUT the behaviour instead of emitting a value
DESCRIPTIVE = re.compile(
    r'printf\("[^"]*(?:priority|Python:|->|\d-step|switch|patterns|attached|usage:|attached \()'
)


def scan() -> list[tuple[str, str, int, int]]:
    hits: list[tuple[str, str, int, int]] = []
    for root, _dirs, names in os.walk(os.path.join(REPO, "src")):
        for name in names:
            if not name.endswith(".c"):
                continue
            path = os.path.join(root, name)
            try:
                text = open(path, encoding="utf-8", errors="replace").read()
            except OSError:
                continue
            for m in SIG.finditer(text):
                end = text.find("\n}", m.end())
                body = text[m.end(): end if end > 0 else m.end() + 900]
                if DESCRIPTIVE.search(body):
                    hits.append((os.path.relpath(path, REPO), m.group(2),
                                 len(body), body.count("printf")))
    return hits


def main() -> int:
    hits = scan()
    by_file: dict[str, int] = {}
    for path, _name, _len, _pc in hits:
        by_file[path] = by_file.get(path, 0) + 1
    print(f"descriptive-printf stubs: {len(hits)} in {len(by_file)} file(s)")
    for path, count in sorted(by_file.items(), key=lambda kv: (-kv[1], kv[0])):
        print(f"  {count:3}  {path}")
    if "--list" in sys.argv:
        for path, name, length, pc in sorted(hits):
            print(f"    {name:58} {length:5}b  {pc} printf   {path}")
    print("\nEach hit must be confirmed by reading the body before its gates are relabelled -- a heuristic")
    print("match is not proof. These are census numbers, NOT parity.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

# WHAT THE CENSUS IMPLIES, measured after the first sweep:
#   Of the 60 zero-logic hits, only 2 resolve to a Python counterpart by name, and neither can be driven from a
#   single argv string: build_tools_parser(subparsers, *, cmd_tools: Callable) builds an argparse tree, and
#   classify_api_error(error: Exception, ...) walks an exception cause chain. A C function shaped
#   `int f(const char *arg)` cannot return a parser tree or traverse exception attributes -- so these are not
#   "unported behaviour awaiting a port", they are functions whose SHAPE was chosen to give a gate something to
#   call. The annotation supplies a parity claim the signature makes impossible to honour.
#   Practical consequence: relabelling them STUB_GATE corrects the record, but porting 60 of them is the wrong
#   work. Most need either a real C parser (and the CLI already parses its own argv) or retirement with their
#   gates marked NON_DISCRIMINATING. Do not start by writing bodies into these functions.
#   Recording this because the tempting next move -- "port the 60 stubs" -- would burn effort manufacturing
#   behaviour for argv shapes no caller uses.

# SECOND STRUCTURAL FINDING -- gates that trace the return value of a printf-shaped function.
# hermes_cli_journey_py___fade is red on all five inputs with the SAME cup hash, while Python's _fade returns
# different colours per alpha. Reading the C shows why: hermes_cli_journey_u_fade() actually parses the hex,
# applies the alpha and mixes toward the palette background -- the arithmetic is there -- but it REPORTS the
# answer by printf and returns 0. The harness traces WCUP_VALINT(result), i.e. the int, so every input produces
# the identical cup. The gate is structurally unpassable: no implementation of that body can change the traced
# value, because the traced value is the return code, not the result.
# Same shape for the rest of the 81: one-string signature, output via printf, int return. Their 136 gates cannot
# distinguish a correct implementation from a blank one, which is exactly why relabelling rather than rewriting
# was the right call -- and why "reshape the function to RETURN the value" has to come before any porting.
# MEASURED split, after restricting the signature to descriptive-algorithm printers (priority / -step /
# attached) so legitimate usage-printing CLI code is excluded: 61 such functions, and the gates bound to them
# divide 61 VALINT / 43 VALSTR. So the blanket claim "all unpassable" is WRONG: the 43 VALSTR gates trace the
# printed text and could discriminate a correct implementation. Only the 61 VALINT ones are structurally
# unpassable -- they trace the exit status of a function that reports by printf.
# First attempt counted 2,916 "printf-shaped stubs" because the keyword list included "usage:", which matches
# every legitimate CLI help printer. The number was an artifact of the pattern, not a finding.
# Checkable claim: grep a harness for WCUP_VALINT vs WCUP_VALSTR -- a VALINT gate on a printf-shaped
# function measures the exit code, nothing else.
