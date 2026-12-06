#!/usr/bin/env python3
"""Bake flow-oracle fixtures: run each C harness over its case list and record what the C actually returns.

WHY THIS EXISTS. Every flow oracle in this tree compares the LIVE Python semantics against `rec["out"]` -- the
expectation RECORDED in the fixture. The generators only emit {"func", "in"}. Nothing in the tree produced `out`,
so tests/oracle_model_metadata_flow.py and _flow2.py could never pass: they report one mismatch per case with
C=null, and run without a fixture they print "0 cases, 0 mismatches" while exiting 1. Both read like a pass and
neither had ever compared a single value. Measured before this script existed: 177/177 and 42/42 "mismatches";
after baking, 177/177 and 42/42 PASS.

The harness halves that produce the values are committed tests (t_port_<flow>.c): each reads {"func","in"} lines
from stdin and emits {"func","in","out"}. This script is the missing glue.

USAGE
    python tests/bake_flow_fixtures.py            # bake every registered flow, then run its oracle
    python tests/bake_flow_fixtures.py --check    # bake to a temp file and diff against the committed fixture
                                                  # (fails when the port changed without a re-bake)

PIPELINE for a new flow: gen_<flow>_cases.py writes {"func","in"}; this script appends "out"; the oracle diffs it.
Re-running the GENERATOR strips `out` again, so always re-bake afterwards -- that is why --check exists.
"""
from __future__ import annotations

import os
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC") or os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "gcc.exe")
_WINLIBS_ROOT = os.path.dirname(os.environ.get("WINLIBS", r"C:\winlibs\mingw64").rstrip("\\/"))
PYBIN = os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), ".venv", "Scripts", "python.exe")
BIN = os.path.join(REPO, ".testbin")

# (label, harness source, PORT source it #includes, fixture, oracle)
# The port path is explicit, not derived from the label: model_metadata_flow.c lives in src/cli/ while
# model_metadata_flow2.c lives in src/agent/, and guessing turned a staleness check into a crash.
FLOWS = [
    ("model_metadata_flow", "tests/t_port_model_metadata_flow.c", "src/cli/model_metadata_flow.c",
     "tests/fixtures/model_metadata_flow.jsonl", "tests/oracle_model_metadata_flow.py"),
    ("model_metadata_flow2", "tests/t_port_model_metadata_flow2.c", "src/agent/model_metadata_flow2.c",
     "tests/fixtures/model_metadata_flow2.jsonl", "tests/oracle_model_metadata_flow2.py"),
]

INCLUDES = ["-I", "include/compat", "-I", "include", "-I", "lib", "-I", "src", "-I", "lib/libjson",
            "-I", "lib/libregex", "-I", "lib/libhash", "-I", os.path.join(_WINLIBS_ROOT, "extra-inc"),
            "-D_GNU_SOURCE", "-include", "hermes_win32.h"]


def build(label: str, harness: str, port_src: str) -> str:
    exe = os.path.join(BIN, f"{label}_bake.exe")
    os.makedirs(BIN, exist_ok=True)
    # COMPILE the harness + libjson only. port_src is NOT compiled here: the harness `#include`s it, so adding
    # it again defines every symbol twice ("multiple definition of mm_register_builtin_seam"). It is used for the
    # staleness check, which is the only thing that needs to know the port's mtime.
    srcs = [harness, "lib/libjson/json.c"]
    paths = [os.path.join(REPO, s) for s in srcs + [port_src]]
    if os.path.isfile(exe) and os.path.getmtime(exe) > max(os.path.getmtime(f) for f in paths if os.path.isfile(f)):
        return exe
    res = subprocess.run([CC] + [os.path.join(REPO, s) for s in srcs]
                         + ["-o", exe] + INCLUDES, cwd=REPO, capture_output=True, text=True)
    if res.returncode != 0 or not os.path.isfile(exe):
        raise SystemExit(f"[{label}] harness build failed:\n{res.stderr[-1500:]}")
    return exe


def main() -> int:
    check = "--check" in sys.argv
    failures = 0
    for label, harness, port_src, fixture, oracle in FLOWS:
        exe = build(label, harness, port_src)
        path = os.path.join(REPO, fixture)
        with open(path, "rb") as fh:
            cases = fh.read()
        baked = subprocess.run([exe], input=cases, capture_output=True)
        if baked.returncode != 0 or not baked.stdout.strip():
            print(f"[{label}] harness produced nothing (rc={baked.returncode}): {baked.stderr[-400:]!r}")
            failures += 1
            continue
        n_in = cases.count(b"\n")
        n_out = baked.stdout.count(b"\n")
        if n_in != n_out:
            # A count difference means the harness dropped or merged a case: comparing then is meaningless.
            print(f"[{label}] case count changed by the bake: {n_in} in, {n_out} out")
            failures += 1
            continue

        if check:
            if baked.stdout.rstrip(b"\r\n") != cases.rstrip(b"\r\n"):
                print(f"[{label}] fixture is STALE: re-bake (python tests/bake_flow_fixtures.py)")
                failures += 1
            else:
                print(f"[{label}] fixture up to date ({n_out} cases)")
        else:
            with open(path, "wb") as fh:
                fh.write(baked.stdout)
            print(f"[{label}] baked {n_out} cases into {fixture}")

        oracle_run = subprocess.run([PYBIN, os.path.join(REPO, oracle)], input=baked.stdout, capture_output=True)
        tail = (oracle_run.stdout.decode("utf-8", "replace").strip().splitlines() or ["<no output>"])[-1]
        ok = oracle_run.returncode == 0
        print(f"[{label}] oracle rc={oracle_run.returncode}: {tail}")
        if not ok:
            failures += 1
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main())
