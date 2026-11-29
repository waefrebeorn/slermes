#!/usr/bin/env python3
"""Mutation probe: does this gate actually bite?

WHY
---
A green differential gate proves the C agrees with Python on the fixture's inputs. It does NOT prove the gate would
notice if the C were wrong -- a gate whose inputs never reach a branch cannot see that branch, and a fixture suite
tuned to a stub agrees with the stub. The established way to measure this is mutation adequacy: inject small faults
into the implementation and count how many the test catches. A gate with mutation score 0 is blind: its green and
its red are both meaningless, and it must be labelled NON_DISCRIMINATING rather than PORTED.

METHOD
------
For an area with a green oracle:
  1. Locate the port source (gate.json extra_src) and the target function (gate.json c_fn) by brace matching.
  2. Inside that span only, apply one textual mutant at a time from a compile-safe operator set.
  3. Rebuild the harness, run the BAKED fixture through it, grade with the oracle.
       build fails        -> mutant invalid, not counted
       oracle goes red     -> CAUGHT   (the gate can see this fault)
       oracle stays green  -> SURVIVED (this behaviour is invisible to the gate)
  4. Restore the source, verify its sha256 matches the pre-probe value before moving on.

Mutation score = caught / valid. Reported per area; never aggregated into a "parity" claim.

USAGE
  python tests/watercup/mutation_probe.py --limit 8 --mutants 6
  python tests/watercup/mutation_probe.py --only main_desktop_flow2
"""
from __future__ import annotations

import hashlib
import json
import os
import re
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
TESTS = os.path.dirname(HERE)
REPO = os.path.dirname(TESTS)
sys.path.insert(0, TESTS)
sys.path.insert(0, HERE)

import bake_all_oracles as bake  # noqa: E402
import ledger  # noqa: E402
import _lock  # noqa: E402

GATES = os.path.join(HERE, "gates")
FX = bake.FX
OUT = os.path.join(REPO, ".testbin", "mutation_probe.jsonl")


def _sha_text(s: str) -> str:
    return hashlib.sha256(s.encode()).hexdigest()[:16]


SYMINDEX = os.path.join(REPO, ".testbin", "bake_all", "symindex.json")
_sym_cache: dict | None = None


def _syms() -> dict:
    global _sym_cache
    if _sym_cache is None:
        try:
            _sym_cache = json.load(open(SYMINDEX, encoding="utf-8"))
        except (OSError, ValueError):
            _sym_cache = {}
    return _sym_cache


def _obj_to_c(obj: str) -> str:
    """Map a build object to its source: same stem, .c next to where the .o points."""
    src = os.path.splitext(obj)[0] + ".c"
    if os.path.isfile(src):
        return src
    stem = os.path.basename(os.path.splitext(obj)[0])
    for root in ("src", "lib"):
        for dirpath, _d, files in os.walk(os.path.join(REPO, root)):
            if stem + ".c" in files:
                return os.path.join(dirpath, stem + ".c")
    return ""


def port_source(area: str) -> str:
    """The port .c under test, resolved from the harness.

    Three shapes exist:
      `#include "agent/<area>.c"`                  -> inclusion compile, file is named directly
      `#include "<prefix>_<area>.h"`               -> the .c is linked separately and may not share a name
                                                      (1925 `include/noc_*.h` headers are prototypes only:
                                                      appquote -> src/tools/approval_quoted_newlines.c)
      neither                                      -> fall back to the area name
    The symbol index decides shape 2: take the header's declared prototypes and ask which object defines the first.
    """
    harness = os.path.join(TESTS, "t_port_" + area + ".c")
    incs: list[str] = []
    try:
        for line in open(harness, encoding="utf-8", errors="replace"):
            m = re.match(r'\s*#\s*include\s+"([^"]+\.(?:c|h))"', line)
            if m:
                b = os.path.basename(m.group(1))
                if b not in ("hermes_json.h", "json.c", "hermes_win32.h"):
                    incs.append(b)
    except OSError:
        return ""
    # shape 1: a .c include names the port file outright
    index: dict[str, str] = {}
    for root in ("src", "lib", "include"):
        for dirpath, _d, files in os.walk(os.path.join(REPO, root)):
            for f in files:
                if f.endswith(".c") and f not in index:
                    index[f] = os.path.join(dirpath, f)
    for b in incs:
        if b.endswith(".c") and b in index:
            return index[b]
    # shape 2: a header names prototypes; the symbol index names the defining object
    syms = _syms()
    for b in incs:
        if not b.endswith(".h"):
            continue
        try:
            text = open(os.path.join(REPO, "include", b), encoding="utf-8", errors="replace").read()
        except OSError:
            continue
        for m in re.finditer(r"(?m)^[A-Za-z_][\w \t\*]*?\b([A-Za-z_]\w*)\s*\([^;{]*\);", text):
            obj = syms.get(m.group(1))
            if obj:
                c = _obj_to_c(obj)
                if c:
                    return c
    # shape 3: name-based fallbacks
    for stem in (area + ".c", "port_" + area + ".c", "noc_" + area + ".c"):
        if stem in index:
            return index[stem]
    for stem in (area + ".c", "port_" + area + ".c"):
        h = os.path.join(REPO, "include", os.path.splitext(stem)[0] + ".h")
        if os.path.isfile(h):
            try:
                text = open(h, encoding="utf-8", errors="replace").read()
            except OSError:
                continue
            for m in re.finditer(r"(?m)^[A-Za-z_][\w \t\*]*?\b([A-Za-z_]\w*)\s*\([^;{]*\);", text):
                obj = syms.get(m.group(1))
                if obj:
                    c = _obj_to_c(obj)
                    if c:
                        return c
    return ""


def pop_functions(src_path: str) -> list[str]:
    """C function names declared by the port file's own PoP annotations."""
    try:
        text = open(src_path, encoding="utf-8", errors="replace").read()
    except OSError:
        return []
    names: list[str] = []
    for m in re.finditer(r"PoP:\s*([A-Za-z_]\w*)\s*@", text):
        fn = m.group(1)
        if fn not in names:
            names.append(fn)
    if not names:
        # no PoP lines: take the functions this file DEFINES that are also declared in a noc_*.h header
        for m in re.finditer(r"(?m)^[A-Za-z_][\w \t\*]*?\b([A-Za-z_]\w*)\s*\([^;{]*\)\s*\{", text):
            if m.group(1) not in names:
                names.append(m.group(1))
    return names


def function_span(src: str, fn: str) -> tuple[int, int] | None:
    """Byte span of the definition of fn, by brace matching from its opening brace."""
    for m in re.finditer(r"(?m)^[A-Za-z_][\w \t\*]*\b" + re.escape(fn) + r"\s*\([^;{]*$", src):
        brace = src.find("{", m.end())
        if brace < 0:
            continue
        depth = 0
        for i in range(brace, len(src)):
            c = src[i]
            if c == "{":
                depth += 1
            elif c == "}":
                depth -= 1
                if depth == 0:
                    return m.start(), i + 1
    return None


# Compile-safe, single-token faults. Each is (label, from, to).
OPERATORS = [
    ("eq->ne", " == ", " != "),
    ("ne->eq", " != ", " == "),
    ("and->or", " && ", " || "),
    ("lt->le", " < ", " <= "),
    ("return true->false", "return true;", "return false;"),
    ("return false->true", "return false;", "return true;"),
    ("return 1->0", "return 1;", "return 0;"),
    ("return 0->1", "return 0;", "return 1;"),
]


def mutants(src: str, span: tuple[int, int], want: int) -> list[tuple[str, str]]:
    """Generate up to `want` mutant sources, one operator occurrence each, spread through the span."""
    start, end = span
    body = src[start:end]
    out: list[tuple[str, str]] = []
    for label, frm, to in OPERATORS:
        positions = [m.start() for m in re.finditer(re.escape(frm), body)]
        if not positions:
            continue
        # take one occurrence from the middle of the candidate list: the first is usually a guard/signature check
        pos = positions[len(positions) // 2]
        mutated_body = body[:pos] + to + body[pos + len(frm):]
        out.append((f"{label}@{pos}", src[:start] + mutated_body + src[end:]))
        if len(out) >= want:
            break
    return out


def probe(area: str, want: int) -> dict:
    rec = {"area": area, "ts": int(time.time()), "valid": 0, "caught": 0, "survived": 0,
           "invalid": 0, "score": None, "verdict": None, "detail": []}
    src_path = port_source(area)
    fns = pop_functions(src_path) if src_path else []
    if not src_path or not fns:
        rec["verdict"] = "UNMEASURABLE"
        rec["detail"] = [f"no port source/PoP function for this area (src={src_path or 'none'})"]
        return rec
    original = open(src_path, encoding="utf-8", errors="replace").read()
    before = hashlib.sha256(original.encode()).hexdigest()
    # Later additions: the baked-oracle tier has no gate.json, so the target functions come from the port file's
    # own `PoP: <c_fn> @ <py_module>:<py_fn>` lines. Mutate only inside those definitions -- a mutation in an
    # unrelated function would survive for reasons that say nothing about this gate.
    spans = [(fn, function_span(original, fn)) for fn in fns]
    spans = [(fn, sp) for fn, sp in spans if sp]
    if not spans:
        rec["verdict"] = "UNMEASURABLE"
        rec["detail"] = [f"could not locate any PoP function in {os.path.relpath(src_path, REPO)}"]
        return rec
    fixture = os.path.join(FX, area + ".jsonl")
    oracle = os.path.join(TESTS, "oracle_" + area + ".py")
    if not (os.path.isfile(fixture) and os.path.isfile(oracle)):
        rec["verdict"] = "UNMEASURABLE"
        rec["detail"] = ["no fixture/oracle"]
        return rec
    baked = open(fixture, "rb").read()

    # A harness may LINK A PREBUILT OBJECT instead of compiling the source, in which case editing the .c changes
    # nothing and every mutant "survives" -- a false NON_DISCRIMINATING verdict. Guard on the binary itself: identical
    # bytes before and after a mutation mean the mutation never reached the code under test.
    def _exe_hash() -> str:
        p = os.path.join(bake.BIN, area + ".exe")
        try:
            return hashlib.sha256(open(p, "rb").read()).hexdigest()
        except OSError:
            return "missing"

    _exe = os.path.join(bake.BIN, area + ".exe")
    if os.path.isfile(_exe):
        os.remove(_exe)
    bake.build(area)
    baseline_hash = _exe_hash()
    try:
        gen: list[tuple[str, str]] = []
        for fn, sp in spans:
            for lab, mut in mutants(original, sp, max(1, want // len(spans) + 1)):
                gen.append((fn + ":" + lab, mut))
        for label, mutated in gen[:want]:
            exe = os.path.join(bake.BIN, area + ".exe")
            try:
                with open(src_path, "w", encoding="utf-8", newline="\n") as fh:
                    fh.write(mutated)
                if os.path.isfile(exe):
                    os.remove(exe)
                built, why = bake.build(area)
                if not built:
                    rec["invalid"] += 1
                    rec["detail"].append(f"{label}: invalid (build: {why[:70]})")
                    continue
                if _exe_hash() == baseline_hash:
                    rec["invalid"] += 1
                    rec["detail"].append(f"{label}: invalid (binary unchanged -- port linked as a prebuilt object)")
                    continue
                run = subprocess.run([built], input=baked, capture_output=True)
                if run.returncode != 0 or not run.stdout.strip():
                    rec["invalid"] += 1
                    rec["detail"].append(f"{label}: invalid (harness rc={run.returncode})")
                    continue
                rec["valid"] += 1
                grade = subprocess.run([bake.PYBIN, oracle], input=run.stdout, capture_output=True)
                if grade.returncode == 0:
                    rec["survived"] += 1
                    rec["detail"].append(f"{label}: SURVIVED")
                else:
                    rec["caught"] += 1
                    rec["detail"].append(f"{label}: CAUGHT")
            finally:
                with open(src_path, "w", encoding="utf-8", newline="\n") as fh:
                    fh.write(original)
    finally:
        if hashlib.sha256(open(src_path, encoding="utf-8", errors="replace").read().encode()).hexdigest() != before:
            rec["verdict"] = "SOURCE_NOT_RESTORED"
            rec["detail"].append(f"!! {src_path} differs from its pre-probe content")
            return rec

    if rec["valid"]:
        rec["score"] = round(rec["caught"] / rec["valid"], 3)
        rec["verdict"] = "NON_DISCRIMINATING" if rec["caught"] == 0 else "DISCRIMINATING"
    else:
        rec["verdict"] = "UNMEASURABLE"
        rec["detail"].append("no valid mutant compiled")
    # leave a working binary behind: rebuild from the restored source
    exe = os.path.join(bake.BIN, area + ".exe")
    if os.path.isfile(exe):
        os.remove(exe)
    bake.build(area)
    return rec


def main() -> int:
    args = sys.argv[1:]
    only = None
    limit = 10
    want = 6
    for i, a in enumerate(args):
        if a == "--only" and i + 1 < len(args):
            only = args[i + 1]
        if a == "--limit" and i + 1 < len(args):
            limit = int(args[i + 1])
        if a == "--mutants" and i + 1 < len(args):
            want = int(args[i + 1])

    if not _lock.acquire("mutation_probe"):
        return 2
    try:
        return _main(args, only, limit, want)
    finally:
        _lock.release()


def _main(args, only, limit, want) -> int:
    view = ledger.load_view()
    areas = [a for a, v in sorted(view.items()) if v.get("verdict") == "MEASURED_MATCH"]
    if only:
        areas = [a for a in areas if only in a]
    areas = areas[:limit]
    print(f"probing {len(areas)} measured-green area(s), up to {want} mutant(s) each")

    os.makedirs(bake.BIN, exist_ok=True)
    bake.symbol_index()
    recs = []
    t0 = time.time()
    for a in areas:
        r = probe(a, want)
        recs.append(r)
        print(f"  {r['verdict']:18s} {a:44s} caught={r['caught']}/{r['valid']} "
              f"(invalid={r['invalid']}) {' '.join(r['detail'])[:60]}")
    with open(OUT, "a", encoding="utf-8", newline="\n") as fh:
        for r in recs:
            fh.write(json.dumps(r, sort_keys=True) + "\n")
    blind = sum(1 for r in recs if r["verdict"] == "NON_DISCRIMINATING")
    tot_c = sum(r["caught"] for r in recs)
    tot_v = sum(r["valid"] for r in recs)
    print(f"\n{len(recs)} area(s) in {time.time() - t0:.0f}s | mutants caught {tot_c}/{tot_v} "
          f"({100.0 * tot_c / max(1, tot_v):.0f}% mutation score) | blind gates: {blind}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
