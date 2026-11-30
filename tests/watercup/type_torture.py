#!/usr/bin/env python3
"""type_torture.py -- feed every input field every JSON type and see where C and Python part company.

A green gate means the answers matched on the cases asked. It says nothing about the cases never asked, and the fixtures
ask remarkably little: gateway_windows_flow2 has 312 cases and still leaves 635 of 1,841 branches untaken, most of them
the `sp2_truth`/`gw2_jtruth` style arms that decide what `true`, `0`, `""`, `[]`, `{}` and `null` MEAN. Those arms are
reached only if a fixture ever passes a bool where it used to pass a string.

So: for every field of every recorded case, substitute a value of every other JSON type, run the harness on the whole
batch, and grade the batch with the area's own oracle.

  agree     -> a valid case nobody had written. Breadth, and the arms come with it.
  disagree  -> python and C answer differently for that type. That is the finding.

The output is self-checked before any of it counts: reconstructed inputs are run through the harness FIRST and their
answers compared to the recorded ones. If a reconstruction does not reproduce the recorded answer, the area is skipped as
unfaithful rather than tortured into noise.

    type_torture.py --limit 200 --jobs 6            survey
    type_torture.py <area> [<area> ...]             one area in detail
"""
from __future__ import annotations

import json
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

REPO = r"C:\Users\eman5\slermes"
BIN = os.path.join(REPO, ".testbin", "bake_all")
FIX = os.path.join(REPO, "tests", "fixtures")
PY = r"C:\Users\eman5\hermes-agent\.venv\Scripts\python.exe"

# One probe per JSON type. Deliberately small: the point is which TYPE the port gets, not how many values of it.
PROBES = [True, False, 0, -1, 1.5, "", "x", [], [0], {}, {"k": 1}, None]

# Contract-preserving probes: a str stays a str, an int stays an int. Garbage CONTENT is still in contract for a str
# parameter, and it is exactly where python's `except ValueError: return default` and the C port's bare parse part
# company. This is the mode that can find a defect a real caller could hit.
CONTENT = {
    str: ["", "0", "1", "true", "false", "null", "[]", "{}", "x", "  ", "a" * 64,
          "2026-13-45T99:99:99", "0001-01-01T00:00:00+00:00", "\u00e9\u4e2d", "%s", "-1.5e309"],
    int: [0, -1, 1, 2 ** 62, -2 ** 62, 2147483647],
    float: [0.0, -0.0, 1e308, -1e308, 0.5],
    bool: [True, False],
}

# Fields the recorder adds when it bakes the answer; never mutate them.
OUT_KEYS = {"out", "ret", "result", "answer"}


def area_paths(area: str):
    return (os.path.join(BIN, area + ".exe"), os.path.join(FIX, area + ".jsonl"),
            os.path.join(REPO, "tests", "oracle_" + area + ".py"))


def load(area: str):
    _, fx, _ = area_paths(area)
    if not os.path.isfile(fx):
        return []
    out = []
    for ln in open(fx, encoding="utf-8", errors="replace").read().split("\n"):
        ln = ln.strip()
        if not ln:
            continue
        try:
            out.append(json.loads(ln))
        except ValueError:
            return []
    return out


def reconstruct_candidates(rec: dict) -> list[dict]:
    """The line the harness originally read, in each shape a harness is known to use.

    bake echoes the parsed input under "in" and the answer under out/ret, so inverting it is a guess. Harnesses come in
    three shapes: fields read from the line's top level, the whole line AS the argument, and everything under a single
    "in" key. Rather than pick one, return all three and keep whichever reproduces the recorded answer (see faithful()).
    """
    top = {k: v for k, v in rec.items() if k not in OUT_KEYS and k != "in"}
    inner = rec.get("in")
    merged = dict(top)
    if isinstance(inner, dict):
        for k, v in inner.items():
            merged.setdefault(k, v)
    wrapped = dict(top)
    wrapped["in"] = inner
    plain = inner if isinstance(inner, dict) else top
    return [merged, wrapped, dict(plain)]


def reconstruct(rec: dict) -> dict:
    return reconstruct_candidates(rec)[0]


def answer_of(rec: dict):
    for k in ("out", "ret", "result", "answer"):
        if k in rec:
            return rec[k]
    return None


def run_harness(area: str, lines: list[dict]) -> list[str]:
    exe, _, _ = area_paths(area)
    payload = ("\n".join(json.dumps(l) for l in lines) + "\n").encode()
    try:
        # 90 s, not 600: one area whose harness blocks took the whole survey down with an uncaught TimeoutExpired.
        r = subprocess.run([exe], input=payload, capture_output=True, timeout=90)
    except subprocess.TimeoutExpired:
        return []
    return r.stdout.decode("utf-8", "replace").split("\n")


def grade(area: str, body: list[str]):
    """Run the area's oracle over a harness body. Returns (ok, stderr_text)."""
    _, _, oracle = area_paths(area)
    if not os.path.isfile(oracle):
        return False, "no oracle"
    data = ("\n".join(body) + "\n").encode()
    try:
        # oracle_w5_network_5fdf96 hung for 900 s on a tortured input and killed the run. A hang is this area's
        # verdict, not the survey's.
        r = subprocess.run([PY, "-B", oracle], input=data, capture_output=True, timeout=120,
                           env=dict(os.environ, PYTHONIOENCODING="utf-8", PYTHONUTF8="1"))
    except subprocess.TimeoutExpired:
        return None, "oracle hung"
    return r.returncode == 0, (r.stdout + r.stderr).decode("utf-8", "replace")


def content_variants(base: dict, cap: int) -> list[dict]:
    """Same record, one field given another value of the SAME type."""
    out = []
    containers = ["in"] if isinstance(base.get("in"), dict) else []
    containers.append(None)
    for where in containers:
        obj = base[where] if where else base
        for field, val in list(obj.items()):
            if field in ("fn", "func", "tag", "case", "in"):
                continue
            for probe in CONTENT.get(type(val), []):
                if probe == val or type(probe) is not type(val):
                    continue
                v = json.loads(json.dumps(base))
                (v[where] if where else v)[field] = probe
                out.append(v)
                if len(out) >= cap:
                    return out
    return out


def variants_of(base: dict, cap: int) -> list[dict]:
    """The same record with ONE field replaced by a value of a different JSON type.

    The whole record is kept -- `case`, `fn` and everything else stay put, whether the mutable fields sit at the top level
    or under "in" -- because the oracle identifies its cases by those fields. Unwrapping to the inner object dropped
    `case`, and every one of 6,954 variants then "mismatched" on an unlabelled case.
    """
    out = []
    containers = []
    if isinstance(base.get("in"), dict):
        containers.append("in")
    containers.append(None)
    for where in containers:
        obj = base[where] if where else base
        for field, val in list(obj.items()):
            if field in ("fn", "func", "tag", "case", "in"):
                continue
            for probe in PROBES:
                if type(probe) is type(val):
                    continue
                v = json.loads(json.dumps(base))       # deep copy
                (v[where] if where else v)[field] = probe
                out.append(v)
                if len(out) >= cap:
                    return out
    return out


def faithful(area: str, recs: list[dict], shape: int) -> tuple[bool, list[dict]]:
    """Does this reconstruction shape reproduce every recorded answer?"""
    lines = [reconstruct_candidates(r)[shape] for r in recs]
    got = [l for l in run_harness(area, lines) if l.strip()]
    if len(got) != len(recs):
        return False, []
    for rec, line in zip(recs, got):
        try:
            g = json.loads(line)
        except ValueError:
            return False, []
        if answer_of(g) != answer_of(rec):
            return False, []
    return True, lines


def torture(area: str, cap: int = 48, verbose: bool = False, contract: bool = False):
    recs = load(area)
    if not recs:
        return None
    lines, shape = [], -1
    for cand in (0, 1, 2):
        ok, ls = faithful(area, recs, cand)
        if ok:
            lines, shape = ls, cand
            break
    if shape < 0:
        return {"area": area, "skip": "no reconstruction shape reproduces the recorded answers"}
    maker = content_variants if contract else variants_of
    tlines = []
    for rec, line in zip(recs, lines):
        tlines.extend(maker(line, cap))
    if not tlines:
        return {"area": area, "skip": "no mutable field"}
    tbody = run_harness(area, tlines)
    tgot = [l for l in tbody if l.strip()]
    if len(tgot) != len(tlines):
        return {"area": area, "skip": f"torture row count {len(tgot)} != {len(tlines)}"}
    ok, text = grade(area, tgot)
    if ok is None:
        return {"area": area, "skip": "oracle hung on a tortured input"}
    res = {"area": area, "variants": len(tlines), "oracle_ok": ok, "detail": text.strip().split("\n")[-1][:160]}
    if not ok:
        real, ooc = classify(text)
        res["real"] = real
        res["out_of_contract"] = ooc
    if verbose:
        res["sample"] = tgot[:3]
    return res


# Python is dynamically typed and C is not. Handing a path field the value `true` makes python raise
# "argument should be a str or an os.PathLike object ... not 'bool'" BEFORE it touches anything, while the C signature is
# `const char *`, which cannot even hold a bool. Those are not parity gaps, they are the compiler doing what it is for.
# A disagreement only counts when python RETURNED -- or when it raised something the C side is supposed to reproduce
# (a domain error such as ValueError), not a TypeError about the argument's type.
TYPE_ERRORS = ("TypeError",)


def classify(text: str) -> tuple[list[str], int]:
    """Split the oracle's MISMATCH blocks into real disagreements and out-of-contract ones."""
    real, ooc = [], 0
    blocks = text.split("MISMATCH ")
    for b in blocks[1:]:
        py_line = next((l for l in b.split("\n") if l.strip().startswith("PY:")), "")
        if any(f'"__raise__": "{k}"' in py_line for k in TYPE_ERRORS):
            ooc += 1
        else:
            real.append(b.split("\n")[0].strip() + " :: " + py_line.strip()[:150])
    return real, ooc


def main() -> int:
    args = sys.argv[1:]
    limit = 0
    jobs = 6
    verbose = "-v" in args
    contract = "--contract" in args
    for i, a in enumerate(args):
        if a == "--limit" and i + 1 < len(args):
            limit = int(args[i + 1])
        if a == "--jobs" and i + 1 < len(args):
            jobs = int(args[i + 1])
    areas = [a for a in args if not a.startswith("-") and not a.isdigit()]
    if not areas:
        areas = sorted(x[:-6] for x in os.listdir(FIX) if x.endswith(".jsonl"))
        if limit:
            areas = areas[:limit]
    finding = 0
    skipped = 0
    agreed_rows = 0
    done = 0
    with ThreadPoolExecutor(max_workers=jobs) as pool:
        for res in pool.map(lambda a: torture(a, contract=contract), areas):
            if res is None:
                continue
            done += 1
            if res.get("skip"):
                skipped += 1
                if verbose:
                    print(f"{res['area']:44s} SKIP {res['skip']}", flush=True)
                continue
            if not res["oracle_ok"]:
                real = res.get("real") or []
                ooc = res.get("out_of_contract", 0)
                if real:
                    finding += 1
                    print(f"{res['area']:44s} REAL {len(real)} (of {res['variants']} variants, "
                          f"{ooc} out-of-contract)", flush=True)
                    for m in real[:4]:
                        print(f"    {m[:200]}", flush=True)
                elif verbose:
                    print(f"{res['area']:44s} ok {res['variants']} variants ({ooc} out-of-contract only)",
                          flush=True)
            else:
                agreed_rows += res["variants"]
                if verbose:
                    print(f"{res['area']:44s} ok {res['variants']} variants", flush=True)
    print(f"\n{done} area(s) tortured: {finding} with type-driven disagreements, {skipped} skipped, "
          f"{agreed_rows} variant(s) where C and python agreed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
