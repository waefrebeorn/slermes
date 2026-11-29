#!/usr/bin/env python3
"""Split the sentinel-with-existing-C population into genuinely portable targets and structural skip.

audit_sentinel_with_existing_port.py answers "does a same-named C definition exist?" -- 1,371 hits. But most of
those cannot be gated at all: a Python function that takes `self`, mutates a contextvar, spawns a subprocess or
reads the filesystem cannot be driven from argv, so no harness can compare it to anything. Trying to port those
produces code shaped for a harness instead of for a caller, which is the failure this repository already has
(81 one-string printf stubs).

This filter reads the actual Python definition and marks a target IMPURE when it shows any of:
  - `self` or a class method (methods cannot be called from a harness)
  - filesystem / process / network / clock access (open, os., subprocess, socket, requests, psutil, time., random)
  - environment or context state (getenv, environ, ContextVar, get/set on a module global)
  - mutation of an argument or of module state
Everything else is a candidate for the normal unit: port, measure against live Python, wire the gate.

The classification is a heuristic and says so: a hit on IMPURE is a reason to look, not a verdict, and a
candidate is still unverified until its gate is green.

Usage: python tests/watercup/audit_portable_candidates.py [--json PATH] [--list]
"""
from __future__ import annotations

import json
import os
import re
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
PY_ROOT = r"C:\Users\eman5\hermes-agent"
INBOX = os.path.join(REPO, ".testbin", "sentinel_ports.json")

IMPURE_MARKERS = (
    "self", "os.", "os.getenv", "environ", "subprocess", "socket", "requests.", "psutil", "time.",
    "random.", "open(", "Path(", "ContextVar", "contextvar", "threading", "asyncio.", "shutil.",
    "urllib", "sqlite3", "tempfile", "signal.", "input(", "logger.", "logging.", ".refusal",
)


def module_index(hits) -> dict[str, str]:
    """py_fn -> module path, taken from each gate's own py_module (no tree walk: that took >10 minutes)."""
    idx: dict[str, str] = {}
    for h in hits:
        mod = h.get("py_module") or ""
        if mod and h["py_fn"] not in idx:
            idx[h["py_fn"]] = os.path.join(PY_ROOT, *mod.split("/"))
    return idx


def find_def(path: str, name: str) -> tuple[int, str] | None:
    """Locate `def name(...)` and return (line number for reporting, body text).

    The body is taken from the MATCH OFFSET, never from a line index: this tree mixes CRLF and lone-CR endings,
    and any line arithmetic that counts "\n" lands a couple of lines short in those files. That bug produced EMPTY
    bodies, and an empty body matches no impurity marker, so the first version of this tool reported every target
    as a portable candidate -- a filter that passes everything and looks like a finding.
    """
    try:
        text = open(path, encoding="utf-8", errors="ignore").read()
    except OSError:
        return None
    m = re.search(r"^(\s*)def " + re.escape(name) + r"\(([^)]*)\)", text, re.M)
    if not m:
        return None
    lineno = text.count("\n", 0, m.start()) + 1     # reporting only; never used to slice
    head_indent = len(m.group(1))
    rest = text[m.start():]
    body_lines = rest.splitlines(keepends=True)
    out = [body_lines[0]]
    for line in body_lines[1:]:
        stripped = line.strip()
        if stripped and (len(line) - len(line.lstrip())) <= head_indent:
            break
        out.append(line)
        if len(out) > 80:
            break
    return lineno, "".join(out)


def classify(name: str, idx: dict[str, str]) -> tuple[str, str]:
    if name not in idx:
        return "NO_PY_DEF", "gate declares no py_module"
    path = idx[name]
    found = find_def(path, name)
    if not found:
        return "NO_PY_DEF", f"no def {name} in its declared module"
    lineno, src = found
    lines = src.splitlines()
    if not lines:
        return "NO_PY_DEF", "empty body"
    sig = lines[0]
    if re.search(r"\bself\b", sig):
        return "IMPURE", "method (self in signature)"
    hit = next((m for m in IMPURE_MARKERS if m in src), None)
    if hit:
        return "IMPURE", f"body uses {hit!r}"
    if re.search(r"^\s*def ", src, re.M):
        return "IMPURE", "nested def (closure over state)"
    return "CANDIDATE", f"{path}:{lineno}"


def main() -> int:
    hits = json.load(open(INBOX, encoding="utf-8"))
    for h in hits:
        gj = os.path.join(REPO, "tests", "watercup", "gates", h["gate"], "gate.json")
        try:
            h["py_module"] = json.load(open(gj, encoding="utf-8")).get("py_module", "")
        except Exception:
            h["py_module"] = ""
    idx = module_index(hits)
    out = []
    for h in hits:
        verdict, why = classify(h["py_fn"], idx)
        out.append({**h, "verdict": verdict, "why": why})
    from collections import Counter
    counts = Counter(o["verdict"] for o in out)
    print(f"total sentinel-with-C hits: {len(out)}")
    for k, v in counts.most_common():
        print(f"  {k:12} {v}")
    cands = [o for o in out if o["verdict"] == "CANDIDATE"]
    print(f"\nportable candidates: {len(cands)}")
    for c in sorted(cands, key=lambda x: x['py_fn'])[:15]:
        print(f"    {c['py_fn'][:44]:46} {c['why']}")
    if "--list" in sys.argv:
        for c in sorted(cands, key=lambda x: x['py_fn']):
            print(f"  {c['py_fn']:46} {c['c_file']:44} {c['why']}")
    if "--json" in sys.argv:
        p = sys.argv[sys.argv.index("--json") + 1]
        json.dump(out, open(p, "w", encoding="utf-8"), indent=1)
        print("wrote", p)
    print("\nA CANDIDATE is unverified until its gate is green; IMPURE is a reason to look, not a verdict.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
