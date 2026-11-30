#!/usr/bin/env python3
"""mutate_port.py -- would the gate notice a bug in the port?

Coverage says which lines ran. It does not say whether anything would have failed had the line been WRONG: a gate can
execute every branch of a predicate and still assert nothing about it. Mutation testing answers the stronger question --
inject a small fault, rebuild the harness against the mutated port, and see whether the oracle notices.

    killed    -> the gate caught the fault. That is the evidence we want.
    survived  -> the gate ran the code and did not care. THAT is the finding: the area is weaker than its green suggests.

The standard operator set is used, cut to what a source-level mutator can do reliably on C11 without an AST:
  ROR  relational operator replacement   < <= > >= == !=    (each to each other of its family)
  LCR  logical connector replacement     && <-> ||
  NEG  condition negation                if (x) -> if (!x)
  SDL  statement deletion                a whole call/assignment line removed

Mutants that fail to compile are not counted against the gate (they are not meaningful faults); they are reported as
"no build" so the numbers stay honest.

READ THE SCORE AS A LOWER BOUND. It measures ONE inclusion-compiled harness against the mutated source. A second harness
can link the same code as a prebuilt object, and mutating the .c does not touch that object -- so a mutant that "survives"
here may well be caught elsewhere. Measured: `have_response` deleted in chat_completion_helpers_flow.c survives the area's
own 213-case harness AND cch_flow's 94 cases until chat_completion_helpers_flow.o is rebuilt, at which point cch_flow
reports 2 mismatches and the mutant is dead. Re-check any survivor with the object rebuilt before filing it as a hole.

The port source is backed up in memory and restored in a finally block on every path -- a mutation run that dies between
writing a mutant and restoring it would leave the tree broken.

    mutate_port.py <area> [--max N] [--ops ROR,LCR,NEG,SDL] [--seed S]
    mutate_port.py --areas a,b,c --max 12          same, several areas
"""
from __future__ import annotations

import json
import os
import random
import re
import subprocess
import sys
import time

REPO = r"C:\Users\eman5\slermes"
TESTS = os.path.join(REPO, "tests")
BIN = os.path.join(REPO, ".testbin", "bake_all")
EXP = os.path.join(REPO, ".testbin", "expected")
PY = r"C:\Users\eman5\hermes-agent\.venv\Scripts\python.exe"
PY_SH = "/c/Users/eman5/hermes-agent/.venv/Scripts/python.exe"   # same interpreter, POSIX spelling for bash
BASH = r"C:\msys64\usr\bin\bash.exe"

REL = {"<": ["<=", ">", "!="], "<=": ["<", ">=", "=="], ">": [">=", "<", "!="],
       ">=": [">", "<=", "=="], "==": ["!=", "<", ">"], "!=": ["==", "<", ">"]}


def sh(script: str, timeout: int = 900):
    return subprocess.run([BASH, "-lc", 'export PATH=/mingw64/bin:$PATH; '
                                        'export USERPROFILE="C:\\Users\\eman5"; '
                                        'export LOCALAPPDATA="C:\\Users\\eman5\\AppData\\Local"; ' + script],
                          cwd=REPO, capture_output=True, text=True, timeout=timeout)


_SRC_INDEX: dict[str, str] | None = None


def _source_index() -> dict[str, str]:
    """basename -> path for every .c under src/ and lib/, built once.

    The first version walked the whole repository for EVERY area (2,504 x ~14k files) and a simple census timed out at
    five minutes without producing a number.
    """
    global _SRC_INDEX
    if _SRC_INDEX is None:
        idx: dict[str, str] = {}
        for base in ("src", "lib"):
            for root, _dirs, files in os.walk(os.path.join(REPO, base)):
                for f in files:
                    if f.endswith(".c"):
                        idx.setdefault(f, os.path.join(root, f))
        _SRC_INDEX = idx
    return _SRC_INDEX


def port_source(area: str) -> str | None:
    """The port file this harness compiles: its own `#include "*.c"`, else None (object-linked areas are skipped)."""
    harness = os.path.join(TESTS, "t_port_" + area + ".c")
    try:
        src = open(harness, encoding="utf-8", errors="replace").read()
    except OSError:
        return None
    idx = _source_index()
    for m in re.finditer(r'#\s*include\s+"([^"]+\.c)"', src):
        name = os.path.basename(m.group(1))
        if name.startswith("t_port"):
            continue
        path = idx.get(name)
        if path and os.path.isfile(path):
            return path
    return None


def in_string(line: str, pos: int) -> bool:
    """Is character `pos` inside a string or char literal? Mutating there produces a different message, not a fault."""
    q = None
    i = 0
    while i < pos and i < len(line):
        c = line[i]
        if q:
            if c == "\\":
                i += 2
                continue
            if c == q:
                q = None
        elif c in "\"'":
            q = c
        i += 1
    return q is not None


def sites(text: str, ops: set[str]):
    """(line_index, operator, replacement, kind) for every mutable point, in file order."""
    out = []
    lines = text.split("\n")
    for i, line in enumerate(lines):
        if line.lstrip().startswith(("*", "/*", "//", "#include", "#define")):
            continue
        if "ROR" in ops:
            # `->` and `<<`/`>>` are not comparisons: the first made every mutant a compile error ("expected
            # expression before '<'"), which is a broken mutant, not evidence about the gate.
            for m in re.finditer(r"(?<![-<>=!])(<=|>=|==|!=|<|>)(?![=<>])", line):
                if in_string(line, m.start()):
                    continue
                for rep in REL[m.group(1)]:
                    out.append((i, m.group(1), rep, "ROR", m.start()))
        if "LCR" in ops:
            for m in re.finditer(r"(&&|\|\|)", line):
                if in_string(line, m.start()):
                    continue
                out.append((i, m.group(1), "||" if m.group(1) == "&&" else "&&", "LCR", m.start()))
        if "NEG" in ops:
            m = re.match(r"^(\s*)if\s*\((?!!)(.+)\)\s*\{\s*$", line)
            if m and "&&" not in m.group(2) and "||" not in m.group(2):
                # Splice INSIDE the parentheses. The first version recorded the condition text without the source's
                # spacing ("if(err)") and replaced at column 0, producing `if(!(err)) if (err) {` -- a valid NEGATION of
                # nothing, a nested if that never runs. Every NEG verdict until now was measuring that accident.
                open_paren = line.index("(")
                close_paren = line.rindex(")")
                out.append((i, line[open_paren:close_paren + 1],
                            "(!(" + line[open_paren + 1:close_paren] + "))", "NEG", open_paren))
        if "SDL" in ops:
            m = re.match(r"^(\s*)([A-Za-z_][\w\.\->\[\]]*\s*[=(].*;)\s*$", line)
            if m and "return" not in line and "if" not in line and "while" not in line:
                out.append((i, line, m.group(1) + ";", "SDL", 0))
    return out


_BAKE = None


def _bake_module():
    """Imported once. bake's import builds a symbol index; doing that per mutant turned a 2 s compile into a 20 s one."""
    global _BAKE
    if _BAKE is None:
        import importlib.util
        spec = importlib.util.spec_from_file_location("bake", os.path.join(TESTS, "bake_all_oracles.py"))
        _BAKE = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(_BAKE)
    return _BAKE


def fast_compile(area: str) -> str:
    """Compile a single-TU harness straight to its exe, one gcc call.

    bake rebuilds through a keyed cache and takes ~20 s per mutant here, which puts a 6-mutant area at two minutes and a
    whole audit out of reach. For an inclusion-compiled harness the build is one translation unit, so replicate bake's own
    command line and skip the cache entirely: ~2 s.
    """
    harness = os.path.join(TESTS, "t_port_" + area + ".c")
    exe = os.path.join(BIN, area + ".exe")
    bake = _bake_module()
    wanted = []
    for line in open(harness, encoding="utf-8", errors="replace"):
        m = re.match(r'\s*#\s*include\s+"([^"]+\.c)"', line)
        if m:
            b = os.path.basename(m.group(1))
            if b not in wanted:
                wanted.append(b)
    extra_inc: list[str] = []
    dirs = bake._header_dirs()
    for b in wanted:
        for d in dirs:
            if os.path.isfile(os.path.join(d, b)):
                extra_inc += ["-I", d]
                break
    cmd = (list(bake.CC) + [harness, bake._gate_json_obj(bake.INCLUDES)] + bake.INCLUDES + extra_inc
           + ["-o", exe, "-lws2_32", "-LC:/winlibs/extra-libs", "-lpcre2-8", "-ltre", "-lz", "-lcrypto", "-lssl"])
    r = subprocess.run(cmd, cwd=REPO, capture_output=True, text=True)
    if r.returncode == 0 and os.path.isfile(exe):
        return ""
    err = [l for l in r.stderr.splitlines() if "error:" in l]
    return (err[0] if err else "link failed")[:110]


_LINKERS: dict[str, list[str]] | None = None


def linking_areas(obj: str) -> list[str]:
    """Areas whose harness links this object file -- the ones that can catch a mutant the owning area cannot see."""
    global _LINKERS
    if _LINKERS is None:
        m: dict[str, list[str]] = {}
        # bake writes this to BIN/_objcache -- the underscore matters. With the wrong name the map was empty, so
        # --cross found no siblings and silently reported "survived" for mutants a link-mate would have caught.
        cache = os.path.join(BIN, "_objcache")
        names = os.listdir(cache) if os.path.isdir(cache) else []
        for fn in names:
            if not fn.endswith(".json"):
                continue
            area = fn[:-5]
            try:
                d = json.load(open(os.path.join(cache, fn), encoding="utf-8"))
            except (OSError, ValueError):
                continue
            for o in d.get("objs", []):
                m.setdefault(os.path.normcase(o), []).append(area)
        _LINKERS = m
    return [a for a in _LINKERS.get(os.path.normcase(obj), []) if a]


def rebuild_object(src: str) -> str:
    """Compile the port source to its .o with the same flags bake uses."""
    bake = _bake_module()
    obj = src[:-2] + ".o"
    r = subprocess.run(list(bake.CC) + ["-c", src] + bake.INCLUDES + ["-o", obj],
                       cwd=REPO, capture_output=True, text=True)
    return "" if r.returncode == 0 else (r.stderr.strip().splitlines() or ["obj build failed"])[-1][:110]


def run_gate(area: str) -> tuple[str, str]:
    """Rebuild the area's harness and grade it. Returns (verdict, detail)."""
    # The exe and its key MUST go first. bake keys the build on a digest of the object files, and an inclusion-compiled
    # harness (`#include "port.c"`) has no object of its own -- so a mutated port source leaves the key unchanged and
    # bake hands back the old binary. Every mutant then "survives", which reads as a blind gate and is really a stale exe.
    for suffix in ("", ".key"):
        try:
            os.remove(os.path.join(BIN, area + ".exe" + suffix))
        except OSError:
            pass
    bad = fast_compile(area)
    if bad:
        return "no build", bad
    exe = os.path.join(BIN, area + ".exe")
    if not os.path.isfile(exe):
        return "no build", "no exe"
    fx = os.path.join(REPO, "tests", "fixtures", area + ".jsonl")
    data = open(fx, "rb").read()
    try:
        # 30 s: a mutant can make the harness loop forever, and 300 s per mutant is how a 6-mutant area became 30 min.
        run = subprocess.run([exe], input=data, capture_output=True, timeout=30)
    except subprocess.TimeoutExpired:
        return "killed", "harness hung"
    if run.returncode != 0 or not run.stdout.strip():
        return "killed", f"harness rc={run.returncode}"
    env = dict(os.environ, PYTHONIOENCODING="utf-8", PYTHONUTF8="1")
    g = subprocess.run([PY, "-B", os.path.join(TESTS, "oracle_" + area + ".py")], input=run.stdout,
                       capture_output=True, env=env, timeout=600)
    if g.returncode != 0:
        return "killed", (g.stdout + g.stderr).decode("utf-8", "replace").strip().split("\n")[-1][:110]
    return "survived", ""


def recover_leftovers() -> int:
    """Restore any port source a previous run was killed in the middle of mutating.

    The in-memory `finally` covers every normal path, but a killed process (a shell timeout, a lost kernel) leaves the
    mutant on disk. Observed exactly once: src/cli/gateway_windows_flow2.c came back with one line changed. So the
    original is written beside the file before the first mutation and only removed after the last restore.
    """
    fixed = 0
    for root, _dirs, files in os.walk(os.path.join(REPO, "src")):
        for name in files:
            if not name.endswith(".mutbak"):
                continue
            bak = os.path.join(root, name)
            target = bak[:-len(".mutbak")]
            try:
                with open(bak, "rb") as fh:
                    original = fh.read()
                with open(target, "wb") as fh:
                    fh.write(original)
                os.remove(bak)
                fixed += 1
                print(f"  restored {target} from a leftover mutation backup")
            except OSError:
                pass
    return fixed


def grade_only(area: str) -> tuple[str, str]:
    """Run an already-built harness and grade it, without rebuilding."""
    exe = os.path.join(BIN, area + ".exe")
    fx = os.path.join(REPO, "tests", "fixtures", area + ".jsonl")
    if not (os.path.isfile(exe) and os.path.isfile(fx)):
        return "no build", "missing"
    try:
        run = subprocess.run([exe], input=open(fx, "rb").read(), capture_output=True, timeout=60)
    except subprocess.TimeoutExpired:
        return "killed", "harness hung"
    if run.returncode != 0 or not run.stdout.strip():
        return "killed", f"harness rc={run.returncode}"
    g = subprocess.run([PY, "-B", os.path.join(TESTS, "oracle_" + area + ".py")], input=run.stdout,
                       capture_output=True, env=dict(os.environ, PYTHONIOENCODING="utf-8", PYTHONUTF8="1"),
                       timeout=180)
    return ("killed" if g.returncode != 0 else "survived"), (
        (g.stdout + g.stderr).decode("utf-8", "replace").strip().split("\n")[-1][:110] if g.returncode else "")


# No leading \b: `ws1_sb_print(` has no word boundary before "sb_print" (underscore is a word character), so the first
# pattern left a print statement classified as a real survivor.
EQUIVALENT = re.compile(r"\w*(free|print|log|puts|append)\w*\s*\(")


FOR_LITERAL = re.compile(r"\bfor\s*\([^;]*;[^;]*\b\w+\s*(?:<|!=)\s*\d+\s*;[^)]*\+\+")
LOOP_EQ = re.compile(r"[<>!=]=?|!=|<")


def equivalent_by_shape(kind: str, line: str, old: str, new: str) -> str:
    """Equivalences provable from the line alone, so no fixture is expected to kill them.

    `<` <-> `!=` on a `for` whose bound is a literal and whose step is +1 iterates exactly the same values: 0..4 either
    way. Careful with the neighbours -- `<` -> `<=` on the same loop DOES take one extra iteration and is a real mutant.
    """
    if kind == "ROR" and {old, new} == {"<", "!="} and FOR_LITERAL.search(line):
        return "literal-bound for loop: < and != iterate identically"
    return ""


def classify_survivor(kind: str, removed: str) -> bool:
    """Is deleting this statement invisible to any output comparison?

    Removing `free(x)` leaks; removing a print or a log append changes nothing a gate compares. Calling those "survived"
    overstates the gap the way counting a compile error would: they are equivalent mutants, and a mutation score that
    folds them in measures the language, not the test suite.
    """
    return kind == "SDL" and bool(EQUIVALENT.search(removed))


def mutate(area: str, max_mutants: int, ops: set[str], seed: int, only_line: int = 0, cross: bool = False,
           deadline: float | None = None, max_sibs: int = 3):
    path = port_source(area)
    if not path:
        return {"area": area, "skip": "no included port source (object-linked area)"}
    original = open(path, "rb").read()
    bak = path + ".mutbak"
    with open(bak, "wb") as fh:      # crash-safe backup, restored by recover_leftovers() on the next run
        fh.write(original)
    text = original.decode("utf-8", "surrogateescape")
    cand = sites(text, ops)
    if not cand:
        return {"area": area, "skip": "no mutable site"}
    if only_line:
        cand = [c for c in cand if c[0] + 1 == only_line]
        rnd = random.Random(seed)
    else:
        rnd = random.Random(seed)
        rnd.shuffle(cand)
    picked, seen = [], set()
    for s in cand:
        k = (s[0], s[4])
        if k in seen:
            continue
        seen.add(k)
        picked.append(s)
        if len(picked) >= max_mutants:
            break
    lines = text.split("\n")
    results = []
    try:
        for (idx, old, new, kind, col) in picked:
            if deadline is not None and time.time() > deadline:
                # Stop cleanly BETWEEN mutants. A survey killed mid-mutation used to strand a mutated source on disk;
                # the finally restores, but only if the process gets to run it.
                print(f"    [budget] stopping after {len(results)} mutant(s)", flush=True)
                break
            # Splice at the MATCH COLUMN. `line.replace(old,new,1)` hits the first occurrence in the line, and a line
            # like `if (e->state > 0)` has a `>` inside `->` before the comparison -- the mutant then became a compile
            # error ("expected expression before '<'") and was counted as "no build", i.e. a broken mutant blamed on
            # the gate.
            mutant_line = (lines[idx][:col] + new + lines[idx][col + len(old):]) if kind != "SDL" else new
            if mutant_line == lines[idx]:
                continue
            mutated = "\n".join(lines[:idx] + [mutant_line] + lines[idx + 1:])
            with open(path, "wb") as fh:
                fh.write(mutated.encode("utf-8", "surrogateescape"))
            if os.environ.get("MP_DEBUG"):
                print(f"    [dbg] line {idx+1} col {col}: {mutant_line.strip()[:100]}", flush=True)
            verdict, detail = run_gate(area)
            if verdict == "survived" and cross:
                # The owning harness may not reach this code at all, and a SIBLING area that links the same object
                # certainly cannot see the mutant until that object is rebuilt -- this is the difference between "the
                # suite cannot catch it" and "the harness I picked cannot see it".
                obj = path[:-2] + ".o"
                sibs = linking_areas(obj)
                if not sibs:
                    print("    [cross] no area links " + os.path.basename(obj), flush=True)
                saved = open(obj, "rb").read() if os.path.isfile(obj) else None
                if rebuild_object(path):
                    verdict, detail = "no build", "obj build failed"
                else:
                    for sib in sibs[:max_sibs]:
                        if sib == area:
                            continue
                        sh(f'cd /c/Users/eman5/slermes && {PY_SH} tests/bake_all_oracles.py --only {sib} --force')
                        v2, d2 = grade_only(sib)
                        if v2 == "killed":
                            verdict, detail = "killed", f"by {sib}: {d2}"
                            break
                if saved is not None:
                    with open(obj, "wb") as fh:
                        fh.write(saved)
            if verdict == "survived" and classify_survivor(kind, old):
                verdict, detail = "equivalent", "memory or output-free statement"
            if verdict == "survived":
                why = equivalent_by_shape(kind, lines[idx], old, new)
                if why:
                    verdict, detail = "equivalent", why
            results.append((kind, idx + 1, old, new, verdict, detail))
            print(f"  {kind} line {idx+1:5d}  {old[:28]!r} -> {new[:28]!r}  {verdict.upper()}"
                  f"{'  ' + detail if detail else ''}", flush=True)
    finally:
        with open(path, "wb") as fh:
            fh.write(original)
        try:
            os.remove(bak)
        except OSError:
            pass
        # Restore through BAKE, not fast_compile: the fast build uses different flags, so the exe it leaves behind has
        # different bytes from the one the expectation was keyed against and the next sweep reports "binary changed".
        sh(f'cd /c/Users/eman5/slermes && {PY_SH} tests/bake_all_oracles.py --only {area} --force')
    return {"area": area, "path": path, "results": results}


def main() -> int:
    args = sys.argv[1:]
    max_mutants, seed, only_line = 10, 7, 0
    ops = {"ROR", "LCR", "NEG", "SDL"}
    cross = "--cross" in args
    budget = 0
    for i, a in enumerate(args):
        if a == "--budget" and i + 1 < len(args):
            budget = int(args[i + 1])
    areas: list[str] = []
    for i, a in enumerate(args):
        if a == "--max" and i + 1 < len(args):
            max_mutants = int(args[i + 1])
        elif a == "--seed" and i + 1 < len(args):
            seed = int(args[i + 1])
        elif a == "--line" and i + 1 < len(args):
            only_line = int(args[i + 1])
        elif a == "--ops" and i + 1 < len(args):
            ops = {x.strip().upper() for x in args[i + 1].split(",")}
        elif a == "--areas" and i + 1 < len(args):
            areas = [x.strip() for x in args[i + 1].split(",") if x.strip()]
        elif a in ("--ops", "--areas", "--max", "--seed", "--line"):
            continue          # the value token is consumed above; "LCR" used to be read as an area name
        elif not a.startswith("--") and not a.isdigit():
            areas.append(a)
    if not areas:
        print(__doc__)
        return 2
    recover_leftovers()
    totals = {"killed": 0, "survived": 0, "no build": 0, "equivalent": 0}
    survivors = []
    for area in areas:
        print(f"\n== {area}", flush=True)
        res = mutate(area, max_mutants, ops, seed, only_line, cross,
                     deadline=(time.time() + budget) if budget else None)
        if res.get("skip"):
            print(f"  skip: {res['skip']}")
            continue
        for kind, line, old, new, verdict, detail in res["results"]:
            if verdict in totals:
                totals[verdict] += 1
            if verdict == "survived":
                survivors.append((area, kind, line, old, new))
    scored = totals["killed"] + totals["survived"]
    score = 100.0 * totals["killed"] / scored if scored else 100.0
    print(f"\nmutants: {totals['killed']} killed, {totals['survived']} survived, "
          f"{totals['equivalent']} equivalent (free/print/log), {totals['no build']} did not build "
          f"-> mutation score {score:.1f}% of {scored} meaningful mutant(s)")
    for area, kind, line, old, new in survivors[:20]:
        print(f"  SURVIVED {area:38s} {kind} line {line:5d}  {old[:24]!r} -> {new[:24]!r}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
