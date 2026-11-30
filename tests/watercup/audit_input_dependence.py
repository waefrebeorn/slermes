#!/usr/bin/env python3
"""audit_input_dependence.py -- does the port's answer depend on its question?

The mutation audit corrupts the ANSWER field and asks whether the oracle notices. That is necessary and not sufficient:
a harness that ECHOES the fixture's `answer`/`result` field passes it, because corrupting the answer changes the echo and
the oracle -- recomputing from the same fixture -- reports the mismatch. Both sides moved with the fixture, so the gate
looks alive while the port computes nothing.

themeb is the demonstration. `themeb_theme_request_ex(payload, answer_json, ...)` receives the expected answer as a
parameter. Change `payload.theme` to "MUTATED_THEME" and the C output does not move; change `answer` and the output
follows it exactly.

This audit mutates the QUESTION instead: for each record it perturbs one non-answer field (payload/in/args/input/body/...)
and runs the harness twice. A port whose answer never moves has ignored its input -- whether because the harness echoes or
because the port is a stub. Constant-contract areas (no input field at all) are reported separately, not as failures.

Read-only. `--only AREA` (repeatable), `--limit N`, `--jobs N`.
"""
from __future__ import annotations

import concurrent.futures
import glob
import json
import os
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TESTS = os.path.join(REPO, "tests")
BIN = os.path.join(REPO, ".testbin", "bake_all")
FIX = os.path.join(TESTS, "fixtures")
PYBIN = os.environ.get("SLERMES_PY") or r"C:\Users\eman5\hermes-agent\.venv\Scripts\python.exe"

ANSWER_KEYS = ("out", "ret", "result", "answer", "digest", "returned")
INPUT_KEYS = ("payload", "in", "args", "input", "body", "req", "request", "case_in", "kwargs")
VOLATILE = ("expires", "_at", "timestamp", "duration", "elapsed", "_ms", "now", "time")
# Keys that SELECT which function runs. Renaming `args.func` sends the port down an unknown path, where its behaviour is
# not the contract, so a mismatch there is not evidence about the port.
SELECTOR = ("func", "fn", "function", "method", "case", "family", "tag", "name", "kind", "op", "action")


def _records(path):
    text = open(path, encoding="utf-8", errors="replace").read()
    return [ln[:-1] if ln.endswith("\r") else ln for ln in text.split("\n")]


def _perturb(value):
    """A REPLACEMENT, not a tweak. value + "_PROBE" was too gentle: agent_oneshot's strip_code_fence ignores anything
    outside a closed fence, so "<<<fence>>>_PROBE" still answered "hello" and a working port was reported insensitive.
    Replace the value outright, so a port that reads its input almost cannot answer identically."""
    if isinstance(value, bool):
        return not value
    if isinstance(value, (int, float)):
        return 987654321
    if isinstance(value, str):
        return "PROBE_987654321"
    if isinstance(value, list):
        # An EMPTY list stays empty. Inventing an element puts a value of the wrong type where the port expects an object
        # (credential_pool_flow's `_entries` holds objects; a bare string made the port emit [""]), which tests the port's
        # behaviour out of contract rather than its sensitivity to input.
        return [_perturb(v) for v in value] if value else value
    if isinstance(value, dict):
        # Recurse: replacing the container deletes the field names the port dispatches on ({"args": {"text": ""}} ->
        # {"__probe__": 1} made _utf8_len read a missing `args` and answer its default, which is not a defect, it is a
        # different question). Same shape, different content is the only perturbation that isolates input sensitivity.
        return {k: (_perturb(v) if k not in SELECTOR and isinstance(v, (dict, list, str, int, float, bool)) else v)
                for k, v in value.items()} or value
    return "PROBE_987654321"


def _answer_of(rec):
    return {k: rec.get(k) for k in ANSWER_KEYS if k in rec}


def probe(area):
    exe = os.path.join(BIN, area + ".exe")
    fx = os.path.join(FIX, area + ".jsonl")
    if not (os.path.isfile(exe) and os.path.isfile(fx)):
        return None
    lines = [l for l in _records(fx) if l.strip()]
    if not lines:
        return None
    base = subprocess.run([exe], input=("\n".join(lines) + "\n").encode(), capture_output=True, timeout=180)
    if base.returncode != 0:
        return {"area": area, "status": "HARNESS_RC", "rc": base.returncode}
    base_lines = [l for l in base.stdout.decode("utf-8", "replace").split("\n") if l.strip()]
    if len(base_lines) != len(lines):
        return {"area": area, "status": "ROW_COUNT", "asked": len(lines), "got": len(base_lines)}

    # pick the first record that has a perturbable input field
    for idx, raw in enumerate(lines):
        try:
            rec = json.loads(raw)
        except ValueError:
            continue
        key = next((k for k in INPUT_KEYS if isinstance(rec.get(k), (dict, list, str, int, float, bool))), None)
        if key is None:
            continue
        if any(v in key for v in VOLATILE):
            continue
        mut = json.loads(raw)
        mut[key] = _perturb(mut[key])
        lines2 = list(lines)
        lines2[idx] = json.dumps(mut)
        try:
            got = subprocess.run([exe], input=("\n".join(lines2) + "\n").encode(), capture_output=True, timeout=180)
        except subprocess.TimeoutExpired:
            return {"area": area, "status": "HANG"}
        got_lines = [l for l in got.stdout.decode("utf-8", "replace").split("\n") if l.strip()]
        if len(got_lines) != len(base_lines):
            return {"area": area, "status": "ROW_COUNT", "asked": len(lines), "got": len(got_lines)}
        try:
            before = _answer_of(json.loads(base_lines[idx]))
            after = _answer_of(json.loads(got_lines[idx]))
        except ValueError:
            return {"area": area, "status": "BAD_JSON"}
        if before != after:
            return {"area": area, "status": "DEPENDS", "field": key}
        return {"area": area, "status": "INPUT_INSENSITIVE", "field": key}
    return {"area": area, "status": "CONSTANT_CONTRACT"}


def passthrough(area):
    """Does the ANSWER field drive the output? themeb's harness calls themeb_theme_request_ex(payload, answer_json, ...)
    and the emitted `out` followed a changed `answer` exactly while `payload` was ignored: the port is handed the
    expected answer, so the gate cannot tell computing from copying."""
    exe = os.path.join(BIN, area + ".exe")
    fx = os.path.join(FIX, area + ".jsonl")
    if not (os.path.isfile(exe) and os.path.isfile(fx)):
        return None
    lines = [l for l in _records(fx) if l.strip()]
    for idx, raw in enumerate(lines):
        try:
            rec = json.loads(raw)
        except ValueError:
            continue
        for key in ("answer", "result", "expected"):
            if not isinstance(rec.get(key), str) or not rec[key].strip():
                continue
            base = subprocess.run([exe], input=(raw + "\n").encode(), capture_output=True, timeout=120)
            mut = json.loads(raw)
            mut[key] = '{"__probe_passthrough__": 1}'
            after_run = subprocess.run([exe], input=(json.dumps(mut) + "\n").encode(), capture_output=True,
                                      timeout=120)
            try:
                before = _answer_of(json.loads(base.stdout.decode("utf-8", "replace").split("\n")[0]))
                after = _answer_of(json.loads(after_run.stdout.decode("utf-8", "replace").split("\n")[0]))
            except (ValueError, IndexError):
                return None
            if before != after and after and any("__probe_passthrough__" in json.dumps(v) for v in after.values()):
                return {"area": area, "status": "ANSWER_PASSTHROUGH", "field": key}
            return None
    return None


def verify(area):
    """An insensitive area is only a defect if PYTHON is sensitive too.

    Replace the input, run the harness, then hand the harness's own output to the oracle. If the oracle is RED the port
    answered a question python does not answer that way -- the port ignored its input. If the oracle is GREEN, python also
    answers the same thing for that input and the insensitivity is correct behaviour, not a stub."""
    exe = os.path.join(BIN, area + ".exe")
    fx = os.path.join(FIX, area + ".jsonl")
    oracle = os.path.join(TESTS, "oracle_" + area + ".py")
    if not (os.path.isfile(exe) and os.path.isfile(fx) and os.path.isfile(oracle)):
        return None
    lines = [l for l in _records(fx) if l.strip()]
    for idx, raw in enumerate(lines):
        try:
            rec = json.loads(raw)
        except ValueError:
            continue
        key = next((k for k in INPUT_KEYS if isinstance(rec.get(k), (dict, list, str, int, float, bool))), None)
        if key is None:
            continue
        mut = json.loads(raw)
        mut[key] = _perturb(mut[key])
        lines2 = list(lines)
        lines2[idx] = json.dumps(mut)
        run = subprocess.run([exe], input=("\n".join(lines2) + "\n").encode(), capture_output=True, timeout=180)
        if run.returncode != 0:
            return {"area": area, "status": "HARNESS_RC", "rc": run.returncode}
        g = subprocess.run([PYBIN, "-B", oracle], input=run.stdout, capture_output=True, timeout=180)
        if g.returncode != 0:
            tail = (g.stdout + g.stderr).decode("utf-8", "replace").strip().splitlines()
            return {"area": area, "status": "PORT_IGNORES_INPUT", "field": key,
                    "tail": (tail[-1] if tail else "")[:100]}
        return {"area": area, "status": "INSENSITIVE_CORRECT", "field": key}
    return None


def main() -> int:
    args = sys.argv[1:]
    only, limit, jobs = [], None, 6
    for i, a in enumerate(args):
        if a == "--only" and i + 1 < len(args):
            only.append(args[i + 1])
        if a == "--limit" and i + 1 < len(args):
            limit = int(args[i + 1])
        if a == "--jobs" and i + 1 < len(args):
            jobs = int(args[i + 1])
    names = [os.path.basename(p)[:-6] for p in sorted(glob.glob(os.path.join(FIX, "*.jsonl")))]
    if only:
        names = [n for n in names if any(n == o or o in n for o in only)]
    if limit:
        names = names[:limit]

    passthrough_mode = "--passthrough" in args
    verify_mode = "--verify" in args
    results = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as pool:
        fn = verify if verify_mode else (passthrough if passthrough_mode else probe)
        for res in pool.map(fn, names):
            if res:
                results.append(res)
                if res["status"] in ("INPUT_INSENSITIVE", "ANSWER_PASSTHROUGH", "PORT_IGNORES_INPUT",
                                     "INSENSITIVE_CORRECT", "HANG", "BAD_JSON", "ROW_COUNT", "HARNESS_RC"):
                    print(f"{res['status']:16s} {res['area']:46s} {res.get('field','')}", flush=True)

    from collections import Counter
    c = Counter(r["status"] for r in results)
    print(f"\n{len(results)} area(s) probed")
    for k in ("DEPENDS", "INPUT_INSENSITIVE", "ANSWER_PASSTHROUGH", "CONSTANT_CONTRACT", "ROW_COUNT", "BAD_JSON",
              "HANG", "HARNESS_RC"):
        if c.get(k):
            print(f"  {k}={c[k]}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
