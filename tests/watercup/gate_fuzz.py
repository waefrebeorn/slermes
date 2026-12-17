#!/usr/bin/env python3
"""gate_fuzz.py -- differential perturbation of water-cup cup gates (C vs live Python twin).

AUTHED fixtures measure agreement with the AUTHOR, not upstream. So perturb every input
(replace scalar values outright, keep keys/types, NEVER the selector keys that choose which
function runs) and diff C vs the live Python twin again. A gate only counts as measuring if
the output VARIES across the case set on both sides (>1 distinct cup hash) -- a constant-answer
gate is NON_DISCRIMINATING, not a pass. Each gate runs in its OWN subprocess (standalone; the
batch verdict must equal the standalone verdict -- no state leakage between oracles).

    python tests/watercup/gate_fuzz.py <gate> [<gate> ...] [--per-case N]
    python tests/watercup/gate_fuzz.py --sample-green N [--seed-sample S]

Verdicts per gate (quote the SPLIT, never a total):
  MATCH_UNDER_PERTURBATION    all perturbed cups still match C vs live Python
  MISMATCH_UNDER_PERTURBATION some cup differs (real divergence OR a scored seam)
  BUILD_FAIL                  harness/twin failed to build/run
  CANNOT_PERTURB              inputs not perturbable in-contract
  NON_DISCRIMINATING          original fixtures produce one constant output

Seam exclusion: free-text is perturbed with printable ASCII only (never control chars / unicode
spaces -- the C is byte/ASCII-oriented while the twin strips Unicode whitespace, so perturbing
into those scores the SEAM, not the port). Selector keys are never renamed.
Run via a clean env (the terminal bash env breaks the stdlib asyncio import); the gate itself
runs in per-gate subprocesses.
"""
from __future__ import annotations
import argparse, concurrent.futures, copy, json, os, random, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
PY = os.environ.get("SLERMES_PY") or r"C:/msys64/mingw64/bin/python3"
SELECTOR = ("func", "fn", "function", "method", "case", "family", "tag", "name", "kind", "op", "action", "template")

def _perturb_scalar(v, seed, path):
    if isinstance(v, bool): return not v
    if isinstance(v, int): return v + 987654321
    if isinstance(v, float): return v * 7.0 + 0.5
    if isinstance(v, str):
        # valid JSON object/array: perturb a nested scalar, keep it valid JSON
        if len(v) > 1 and v[0] in "{[":
            try:
                parsed = json.loads(v)
                if isinstance(parsed, (dict, list)):
                    return json.dumps(_perturb_scalar(parsed, seed, path))
            except Exception:
                pass
        # valid hex (even length, hex chars): perturb to valid hex (same length, case preserved)
        if len(v) >= 2 and len(v) % 2 == 0 and all(c in "0123456789abcdefABCDEF" for c in v):
            digits = "0123456789abcdef"
            chars = list(v)
            for k in range(0, len(chars), 3):
                c = chars[k]
                j = (int(c, 16) + 1 + (k % 7)) % 16
                chars[k] = digits[j].upper() if c in "ABCDEF" else digits[j]
            return "".join(chars)
        base = "PROBE%s%d" % (seed, abs(hash(path)) % 100000)
        if len(v) > 40:  # long free-text: keep length (still exercises truncation) but change content
            return base + ("X" * max(0, len(v) - len(base)))
        return base  # replace outright (printable ASCII; no control chars / unicode spaces = seam)
    if isinstance(v, list):
        return [_perturb_scalar(x, seed, path + "[%d]" % i) for i, x in enumerate(v)] if v else v
    if isinstance(v, dict):
        return {k: (_perturb_scalar(x, seed, path + "." + k) if (k not in SELECTOR and isinstance(x, (dict, list, str, int, float, bool))) else x)
                for k, x in v.items()} or v
    return v

def _perturb_input(inp, seed, idx):
    if isinstance(inp, str):
        s = inp.strip()
        if s[:1] in "{[":
            try: return json.dumps(_perturb_scalar(json.loads(s), seed, "in%d" % idx), ensure_ascii=False)
            except ValueError: return "PROBE%s%d" % (seed, idx)
        return "PROBE%s%d" % (seed, idx)  # plain string: replace outright
    return inp

def _perturb_inputs(inputs, seed):
    return [_perturb_input(i, seed, k) for k, i in enumerate(inputs)]

def _run_standalone(gate_dir, verbose=False):
    """Run one gate in a FRESH subprocess (standalone). Returns (fail, c_cups, output)."""
    code = (
        "import sys, os, json\n"
        "sys.path.insert(0, r'%s')\n"
        "import wc_run\n"
        "gd = sys.argv[1]\n"
        "g = json.load(open(os.path.join(gd,'gate.json'), encoding='utf-8'))\n"
        "fail, lines = wc_run.run_cup_gate(gd, g, verbose=%s)\n"
        "print('FAIL=', fail)\n"
        "for l in lines:\n"
        "    if 'C cups:' in l or 'PY cups:' in l or 'MISMATCH' in l or 'VERDICT' in l or 'ERROR' in l or 'cup mismatches' in l:\n"
        "        print(l)\n"
    ) % (HERE, "True" if verbose else "False")
    env = dict(os.environ)
    env["WATERCUP_SKIP_DEP_CHECK"] = "1"
    env.setdefault("HERMES_QUARRY", r"C:/Users/eman5/hermes-agent")
    env["SLERMES_ROOT"] = REPO
    r = subprocess.run([PY, "-c", code, gate_dir], capture_output=True, text=True,
                       encoding="utf-8", errors="replace", cwd=REPO, env=env, timeout=300)
    import re
    cups = []
    for l in r.stdout.splitlines():
        m = re.search(r"C cups:\s*\[(.*?)\]", l)
        if m: cups = re.findall(r"[0-9a-f]{10,}", m.group(1))
    fail = None
    for l in r.stdout.splitlines():
        if l.startswith("FAIL="): fail = l.split("=")[1].strip()
    return fail, cups, r.stdout + r.stderr

def _run_perturbed(gate_dir, perturbed_inputs, verbose=False):
    """Perturb gate.json in place (backup/restore in finally) so extra_src/cflags resolve
    against the real gate dir (a temp dir breaks the repo-relative extra_src paths)."""
    gj = os.path.join(gate_dir, "gate.json")
    orig = open(gj, encoding="utf-8").read()
    g = json.loads(orig)
    g["inputs"] = perturbed_inputs
    try:
        json.dump(g, open(gj, "w", encoding="utf-8", newline=""), ensure_ascii=False, indent=2)
        return _run_standalone(gate_dir, verbose=verbose)
    finally:
        open(gj, "w", encoding="utf-8", newline="").write(orig)

def _perturb_scalar_valid(v, seed, path):
    """Minimal-modification perturbation: perturb to a plausible same-kind value
    (append/swap a char, flip case, keep length for long text) -- more in-contract
    than the blunt 'PROBE...' replacement, so MISMATCH under it are trustworthy
    real-divergence candidates (still confirm via single-valid-field)."""
    if isinstance(v, bool): return not v
    if isinstance(v, int): return v + 1 + (abs(seed) % 7)
    if isinstance(v, float): return round(v + 0.5 + (abs(seed) % 3) * 0.25, 6)
    if isinstance(v, str):
        # valid JSON (object/array/scalar/quoted-string): perturb the parsed value and
        # re-serialize, KEEPING it valid JSON (so the perturbation never manufactures an
        # invalid-JSON input -- those are out-of-contract and the C/Py may differ on them)
        try:
            parsed = json.loads(v)
            if isinstance(parsed, (dict, list, str, bool, int, float)) or parsed is None:
                return json.dumps(_perturb_scalar_valid(parsed, seed, path))
        except Exception:
            pass
        # valid hex (even length, hex chars): perturb to valid hex (same length/case, seed-varying)
        if len(v) >= 2 and len(v) % 2 == 0 and all(c in "0123456789abcdefABCDEF" for c in v):
            digits = "0123456789abcdef"
            chars = list(v)
            for k in range(0, len(chars), 3):
                c = chars[k]
                j = (int(c, 16) + 1 + (abs(seed) + k) % 7) % 16
                chars[k] = digits[j].upper() if c in "ABCDEF" else digits[j]
            return "".join(chars)
        # minimal modification of the ORIGINAL string, SEED-VARYING (change one char at a
        # seed/path-dependent index to a different char of the same case -- plausible,
        # same-kind, and different per seed so it explores rather than collapsing)
        if len(v) == 0:
            return "x"
        if len(v) == 1:
            return v.upper() if v.islower() else v.lower()
        if len(v) > 40:
            i = (abs(seed) + sum(ord(c) for c in path)) % len(v)
            c = v[i]
            rep = ("X" if c.islower() else "x") if c.isalpha() else ("0" if c.isdigit() else ("a" if c.isalpha() else c))
            return v[:i] + rep + v[i+1:]
        # short string: flip one char (seed/path-dependent index) to a different char
        i = (abs(seed) + sum(ord(c) for c in path)) % len(v)
        c = v[i]
        if c.isalpha():
            rep = c.upper() if c.islower() else c.lower()
        elif c.isdigit():
            rep = str((int(c) + 1) % 10)
        else:
            rep = "x" if c != "x" else "y"
        return v[:i] + rep + v[i+1:]
    if isinstance(v, list):
        return [_perturb_scalar_valid(x, seed, path + "[%d]" % i) for i, x in enumerate(v)] if v else v
    if isinstance(v, dict):
        return {k: (_perturb_scalar_valid(x, seed, path + "." + k) if (k not in SELECTOR and isinstance(x, (dict, list, str, int, float, bool))) else x)
                for k, x in v.items()} or v
    return v

def _perturb_inputs_valid(inputs, seed):
    return [_perturb_scalar_valid(i, seed, f"in{k}") for k, i in enumerate(inputs)]

def fuzz_gate_valid(gate_dir, per_case=3, seed=1234):
    """Same as fuzz_gate but uses the VALID/minimal perturbation. A multi-cup MISMATCH
    under the VALID perturbation is a trustworthy REAL-divergence candidate (confirm via
    single-valid-field); collapses are instrument limitations, not gate bugs."""
    name = os.path.basename(gate_dir.rstrip("/"))
    gj = os.path.join(gate_dir, "gate.json")
    if not os.path.isfile(gj):
        return {"gate": name, "verdict": "BUILD_FAIL", "detail": "no gate.json"}
    g = json.load(open(gj, encoding="utf-8"))
    inputs = g.get("inputs") or []
    if not inputs:
        return {"gate": name, "verdict": "CANNOT_PERTURB", "detail": "no inputs"}
    fail, cups, out = _run_standalone(gate_dir, verbose=True)
    if len(set(cups)) < 2:
        return {"gate": name, "verdict": "NON_DISCRIMINATING",
                "detail": "original fixtures yield one constant output (%d distinct cups)" % len(set(cups))}
    rounds = []
    for k in range(per_case):
        valid = None
        for extra in (0, 1000, 2000):
            fail, cups, out = _run_perturbed(gate_dir, _perturb_inputs_valid(inputs, seed + k + extra), verbose=True)
            if len(set(cups)) < 2:
                continue
            if fail == "0":
                valid = "MATCH"; break
            if "MISMATCH" in out or "cup mismatches" in out or "caught divergence" in out:
                valid = "MISMATCH"; break
            valid = "BUILD_FAIL"; break
        rounds.append(valid or "COLLAPSED")
    if "MISMATCH" in rounds:
        return {"gate": name, "verdict": "MISMATCH_UNDER_PERTURBATION_VALID",
                "detail": "rounds: %s (multi-cup under VALID perturbation -> real candidate)" % rounds}
    if "BUILD_FAIL" in rounds and "MATCH" not in rounds:
        return {"gate": name, "verdict": "BUILD_FAIL", "detail": "rounds: %s" % rounds}
    if all(v == "MATCH" for v in rounds):
        return {"gate": name, "verdict": "MATCH_UNDER_PERTURBATION_VALID",
                "detail": "%d valid rounds all multi-cup match; %d distinct original cups" % (per_case, len(set(cups)))}
    if all(v == "COLLAPSED" for v in rounds):
        return {"gate": name, "verdict": "PERTURB_COLLAPSED",
                "detail": "every valid perturbation collapsed to one cup (instrument limitation, not a port finding)"}
    if "MATCH" in rounds:
        return {"gate": name, "verdict": "MATCH_UNDER_PERTURBATION_VALID",
                "detail": "valid rounds MATCH, others collapsed: %s" % rounds}
    return {"gate": name, "verdict": "INCONCLUSIVE", "detail": "rounds: %s" % rounds}

def fuzz_gate(gate_dir, per_case=3, seed=1234):
    name = os.path.basename(gate_dir.rstrip("/"))
    gj = os.path.join(gate_dir, "gate.json")
    if not os.path.isfile(gj):
        return {"gate": name, "verdict": "BUILD_FAIL", "detail": "no gate.json"}
    g = json.load(open(gj, encoding="utf-8"))
    inputs = g.get("inputs") or []
    if not inputs:
        return {"gate": name, "verdict": "CANNOT_PERTURB", "detail": "no inputs"}
    # non-discrimination pre-check on the ORIGINAL (must VARY: >1 distinct cup hash)
    fail, cups, out = _run_standalone(gate_dir, verbose=True)
    if len(set(cups)) < 2:
        return {"gate": name, "verdict": "NON_DISCRIMINATING",
                "detail": "original fixtures yield one constant output (%d distinct cups)" % len(set(cups))}
    # perturbation rounds: each perturbs this gate's gate.json in place (backup/restore), standalone.
    # A round that COLLAPSES (<2 distinct cups under perturbation) is a perturbation ARTIFACT
    # (my blunt replacement hit a semantic field -> out-of-contract/constant input), not a port
    # finding. Try alternate seeds; a multi-cup round that still mismatches is a candidate REAL
    # divergence/seam; a multi-cup round that matches is robust.
    rounds = []
    for k in range(per_case):
        valid = None
        for extra in (0, 1000, 2000):
            fail, cups, out = _run_perturbed(gate_dir, _perturb_inputs(inputs, seed + k + extra), verbose=True)
            if len(set(cups)) < 2:
                continue  # collapsed under this perturbation -> artifact, try next seed
            if fail == "0":
                valid = "MATCH"; break
            if "MISMATCH" in out or "cup mismatches" in out or "caught divergence" in out:
                valid = "MISMATCH"; break
            valid = "BUILD_FAIL"; break
        rounds.append(valid or "COLLAPSED")
    if "MISMATCH" in rounds:
        return {"gate": name, "verdict": "MISMATCH_UNDER_PERTURBATION",
                "detail": "rounds: %s (multi-cup divergence under perturbation)" % rounds}
    if "BUILD_FAIL" in rounds and "MATCH" not in rounds:
        return {"gate": name, "verdict": "BUILD_FAIL", "detail": "rounds: %s" % rounds}
    if all(v == "MATCH" for v in rounds):
        return {"gate": name, "verdict": "MATCH_UNDER_PERTURBATION",
                "detail": "%d perturbed rounds, all multi-cup match; %d distinct original cups" % (per_case, len(set(cups)))}
    if all(v == "COLLAPSED" for v in rounds):
        return {"gate": name, "verdict": "PERTURB_COLLAPSED",
                "detail": "every perturbation collapsed to one cup (blunt/out-of-contract perturbation, not a port finding)"}
    # some valid MATCH + some COLLAPSED -> robust on valid rounds
    if "MATCH" in rounds:
        return {"gate": name, "verdict": "MATCH_UNDER_PERTURBATION",
                "detail": "valid rounds MATCH, others collapsed: %s" % rounds}
    return {"gate": name, "verdict": "INCONCLUSIVE", "detail": "rounds: %s" % rounds}

def _green_gates():
    out = []
    for d in sorted(os.listdir(os.path.join(HERE, "gates"))):
        gj = os.path.join(HERE, "gates", d, "gate.json")
        if os.path.isfile(gj):
            try:
                if json.load(open(gj, encoding="utf-8")).get("classification") == "GREEN":
                    out.append(os.path.join(HERE, "gates", d))
            except ValueError:
                pass
    return out

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("gates", nargs="*")
    ap.add_argument("--per-case", type=int, default=3)
    ap.add_argument("--seed", type=int, default=1234)
    ap.add_argument("--jobs", type=int, default=4)
    ap.add_argument("--sample-green", type=int, default=0)
    ap.add_argument("--seed-sample", type=int, default=7)
    a = ap.parse_args()
    if a.sample_green:
        greens = _green_gates()
        rnd = random.Random(a.seed_sample)
        targets = rnd.sample(greens, min(a.sample_green, len(greens)))
        print("# sampling %d of %d GREEN gates (seed %d)" % (len(targets), len(greens), a.seed_sample))
    else:
        targets = [os.path.abspath(g) for g in a.gates]
    results = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=a.jobs) as pool:
        futs = {pool.submit(fuzz_gate, gd, a.per_case, a.seed): gd for gd in targets}
        for f in concurrent.futures.as_completed(futs):
            r = f.result(); results.append(r)
            print("%-50s %s" % (r["gate"][:50], r["verdict"]), flush=True)
    from collections import Counter
    c = Counter(r["verdict"] for r in results)
    print("\n=== SPLIT over %d gates (per-case=%d, seed=%d) ===" % (len(results), a.per_case, a.seed))
    for k in sorted(c, key=lambda x: -c[x]):
        print("  %4d  %s" % (c[k], k))
    return 0

if __name__ == "__main__":
    sys.exit(main())
