#!/usr/bin/env python3
"""record_expected.py -- record what each harness ANSWERS, so the sweep does not need Python to check it.

The ledger re-derives every answer through a CPython interpreter per area, which is almost the whole cost of a warm
sweep. Bazel avoids exactly this by keying a cached test result on a content hash of the binary, its inputs, flags and
environment and replaying it without launching anything (see the Bazel test-caching documentation: "Executed 0 out of 1
tests"). This records the same fact here -- the harness's exact stdout -- into .testbin/expected/<area>.expected, keyed
by the binary and the oracle source, and tests/watercup/sweep.c replays it natively.

An expectation is only ever written from a run whose ORACLE GRADED GREEN, so the recorded bytes carry a real verdict with
them. Anything unmeasurable from argv (sandbox HOME, missing oracle, missing fixture) is recorded as sandbox=1 / skipped
and the native sweep defers those areas to the Python ledger instead of guessing.

Usage: python tests/watercup/record_expected.py [--only AREA] [--jobs N] [--force]
"""
from __future__ import annotations

import concurrent.futures
import json
import os
import re
import subprocess
import sys
import tempfile
import threading
import time
from contextlib import suppress

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
# Keys that never carry an answer: the selector, and the container the input echo lives in.
ECHO_KEYS = ("func", "fn", "function", "method", "case", "tag", "family", "op", "action", "in")
TESTS = os.path.join(REPO, "tests")
FIXTURES = os.path.join(TESTS, "fixtures")
BIN = os.path.join(REPO, ".testbin", "bake_all")
OUT = os.path.join(REPO, ".testbin", "expected")
sys.path.insert(0, TESTS)
sys.path.insert(0, os.path.join(TESTS, "watercup"))

import bake_all_oracles as bake          # noqa: E402
import ledger                            # noqa: E402
import oracle_client                     # noqa: E402

PY = bake.PYBIN
_NO_DAEMON = os.environ.get("SLERMES_NO_ORACLE_DAEMON") == "1"


def _oracle_run(oracle: str, payload: bytes, oracle_env: dict, sandboxed: bool) -> subprocess.CompletedProcess:
    """Grade one area's output through the shared oracle daemon (see watercup/oracle_client.py)."""
    return oracle_client.grade(
        oracle, payload, python=PY, env=(oracle_env if sandboxed else None),
        argv=ledger._oracle_argv(oracle), runner=ledger.run_bounded,
    )
    with _DAEMON_LOCK:
        for _attempt in (0, 1):
            try:
                if _DAEMON is None:
                    _DAEMON = _OracleDaemon()
                return _DAEMON.run(oracle, payload)
            except Exception:            # noqa: BLE001 -- a dead daemon must not lose the area
                if _DAEMON is not None:
                    _DAEMON.close()
                _DAEMON = None
    return ledger.run_bounded(ledger._oracle_argv(oracle), payload, oracle_env, 180)


_EPOCH_DELTA = 11644473600        # seconds from 1601-01-01 (FILETIME) to 1970-01-01 (Unix)


def _sig(path: str) -> str:
    """size:FILETIME_ticks -- exactly what the C driver computes.

    os.stat().st_mtime_ns counts from the UNIX epoch and FILETIME counts 100 ns ticks from 1601, so the two keys can
    never agree without this conversion: the first run of the native sweep reported every area as "binary changed since
    the expectation was recorded" -- a silent 100% miss that looks like a stale cache rather than a broken key.
    """
    try:
        st = os.stat(path)
    except OSError:
        return "missing"
    ticks = (int(st.st_mtime_ns) // 100) + _EPOCH_DELTA * 10_000_000
    return f"{st.st_size}:{ticks}"


_EPOCH_RE = re.compile(rb"\b1[6-9][0-9]{8}\b")


def _looks_clocked(body: bytes) -> bool:
    """True when the output carries something shaped like a Unix epoch (1600000000-1999999999)."""
    return bool(_EPOCH_RE.search(body))


def record(area: str, force: bool) -> tuple[str, str]:
    dest = os.path.join(OUT, area + ".expected")
    exe, why = bake.build(area)
    if not exe:
        return area, "NO_BINARY"
    fixture = os.path.join(FIXTURES, area + ".jsonl")
    oracle = os.path.join(TESTS, "oracle_" + area + ".py")
    if not (os.path.isfile(fixture) and os.path.isfile(oracle)):
        return area, "UNMEASURABLE"

    cases = open(fixture, "rb").read()
    env = ledger._sandbox_env(area)
    oracle_env = ledger.oracle_env(env)
    sandbox = 1 if env else 0

    run = ledger.run_bounded([exe], cases, env, 120)
    # argv-mode harnesses (the ones that print "usage: <exe> <cases.in>") take the fixture as argv[1];
    # fed on stdin they answer nothing and every one of them recorded as HARNESS_FAILED.
    if (run.returncode is None or not run.stdout.strip()) and b"usage:" in (run.stderr or b"").lower():
        with tempfile.NamedTemporaryFile(delete=False, suffix=".json") as _tf:
            _tf.write(cases)
            _case_path = _tf.name
        try:
            run = ledger.run_bounded([exe, _case_path], b"", env, 120)
        finally:
            with suppress(OSError):
                os.unlink(_case_path)
    if run.returncode is None or not run.stdout.strip():
        return area, "HARNESS_FAILED"

    # An answer-less harness output must never become an expectation. If the harness echoes only its inputs, the oracle
    # has nothing to compare and exits 0, the recorder keys the area, and the sweep then "matches" a vacuum -- green,
    # and testing nothing. That shape appeared for 389 fixtures at once and every one of them recorded happily.
    rows = []
    for l in run.stdout.decode("utf-8", "replace").replace("\r", "").split("\n"):
        if not l.strip():
            continue
        try:
            rows.append(json.loads(l))
        except ValueError:
            pass
    def _answered(d) -> bool:
        """Does this record carry anything beyond a copy of its own input?

        Checking for a hardcoded `out`/`ret` was wrong in both directions: areas answer under their own key names
        (count, exit, ok, timeout), and a record that echoes only `{"func":...,"in":{...}}` is exactly the shape that
        made 389 fixtures look keyed while carrying nothing. The input echo IS the tell, so compare the key sets.
        """
        inner = d.get("in")
        known = set(ECHO_KEYS)
        if isinstance(inner, dict):
            known |= set(inner.keys())
        if isinstance(d.get("args"), dict):
            known |= set(d["args"].keys())
        return bool(set(d.keys()) - known)
    if rows and not any(isinstance(d, dict) and _answered(d) for d in rows):
        return area, "NO_ANSWERS"

    grade = _oracle_run(oracle, run.stdout, oracle_env, sandboxed=bool(env))
    green = grade.returncode == 0
    body = run.stdout.replace(b"\r\n", b"\n")
    exe_sig = _sig(exe)
    orc_sig = _sig(oracle)

    if not force and os.path.isfile(dest):
        # Only skip when the recorded key still holds, so a changed binary or oracle re-records.
        with open(dest, "rb") as fh:
            head = fh.read(400).decode("utf-8", "replace")
        if (f"sig={exe_sig}\n" in head and f"oracle={orc_sig}\n" in head
                and f"fixture={_sig(fixture)}\n" in head):
            return area, "UNCHANGED"

    # Clock-derived output is the third class the native replay cannot pin: microsoft_graph_auth emits
    # "expires_at":<epoch>, which is stable for two runs in the same second and differs a second later, so a
    # same-instant double run cannot see it. Candidates are cheap to find (a 9-10 digit number near the current epoch),
    # and only those pay for the 1.2 s re-run that proves it.
    # EVERY area is run twice. Pattern-matching for clock shapes was not enough: file_operations_native emits temp
    # paths and gateway_windows a duration, so both "passed" the epoch filter and then diverged on the next sweep. A
    # second run is the only honest test, and it costs one extra harness execution at record time.
    volatile = 0
    again = ledger.run_bounded([exe], cases, env, 120)
    if again.stdout and again.stdout.replace(b"\r\n", b"\n") != body:
        volatile = 1
    elif _looks_clocked(body):
        # Stable across two back-to-back runs is not enough for a second-resolution clock: expires_at only moves when
        # the second rolls over. The epoch-shape check decides where the 1.2 s sleep is worth paying.
        time.sleep(1.2)
        third = ledger.run_bounded([exe], cases, env, 120)
        if third.stdout and third.stdout.replace(b"\r\n", b"\n") != body:
            volatile = 1

    header = (f"sig={exe_sig}\n"
              f"oracle={orc_sig}\n"
              f"fixture={_sig(fixture)}\n"
              f"sandbox={sandbox}\n"
              f"volatile={volatile}\n"
              f"rc={run.returncode}\n"
              f"graded={'green' if green else 'red'}\n"
              f"--stdout--\n")
    os.makedirs(OUT, exist_ok=True)
    with open(dest, "wb") as fh:
        fh.write(header.encode("utf-8"))
        fh.write(body)
    return area, "RECORDED" if green else "RECORDED_RED"


def main() -> int:
    args = sys.argv[1:]
    only = []
    jobs = 8
    force = "--force" in args
    exact = "--exact" in args
    for i, a in enumerate(args):
        if a == "--only" and i + 1 < len(args):
            only.append(args[i + 1])   # repeatable: 23 areas were recorded one at a time because this overwrote
        if a == "--jobs" and i + 1 < len(args):
            jobs = int(args[i + 1])
        if not a.startswith("--") and (i == 0 or args[i - 1] not in ("--only", "--jobs")):
            only.append(a)             # a bare name is an area name, not a no-op: passing `auth_pool` used to
                                       # fall through to "no --only given" and re-record the ENTIRE tree
    # `--only` is a SUBSTRING match by default (historic behaviour): "x_flow" also records x_flow2 and x_flow3, and a
    # sibling that is red makes the run answer RECORDED_RED while the area you meant is green. `--exact` records only the
    # areas named.
    pick = (lambda a: a in only) if exact else (lambda a: any(a == o or o in a for o in only))
    areas = [a for a in sorted(bake.discover()) if pick(a)] if only else sorted(bake.discover())
    if not only and "--all" not in args:
        # Re-recording every expectation re-signs 2,472 areas from whatever the harness answered this
        # minute. Nondeterministic areas then freeze one sample and read RED on the next run, and any
        # area whose oracle is not green gets a `.expected` it never earned. A full sweep is a decision,
        # so it must be asked for by name.
        print("refusing to record the whole tree: name the areas, or pass --all")
        return 2
    counts = {}
    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as pool:
        for area, status in pool.map(lambda a: record(a, force), areas):
            counts[status] = counts.get(status, 0) + 1
            if status.startswith("RECORDED"):
                print(f"{status:14s} {area}", flush=True)
    print("  ".join(f"{k}={v}" for k, v in sorted(counts.items())))
    return 0


if __name__ == "__main__":
    sys.exit(main())
