#!/usr/bin/env python3
"""Verdict ledger + incremental, parallel bake runner.

WHY THIS EXISTS
---------------
The bake workflow reported one line of text per area, so the only durable record of a run was stdout that scrolled
away -- and every re-run re-did work that had not changed. Research on differential testing says the same thing
twice: a differential oracle must distinguish INDETERMINATE from PASS, and an incremental runner must key its cache
on everything the outcome depends on (test impact analysis). This module implements both, and it is the single
machine-readable source of truth for "what has actually been measured".

VERDICT VOCABULARY (exactly one per area, never inferred from an annotation)
---------------------------------------------------------------------------
  MEASURED_MATCH     oracle green against live Python on a baked fixture. The only verdict that counts as parity.
  MEASURED_DIVERGENT oracle red. Carries `divergence`: the first differing trace path, or the oracle's tail.
  NON_DISCRIMINATING the port's own behaviour can be mutated without the oracle noticing -- the gate cannot see a
                     bug, so neither its green nor its red means anything. Establishes by mutation_probe.py.
  FAKE_PORT          the port reads the expected answer out of its own argument (echo / tab-encoded state flag).
                     Detected structurally; a fixture suite over such a function proves nothing however tailored.
  DEAD_PATH          the gate names a py_module that is not on disk: nothing to compare against.
  UNMEASURABLE       no fixture, no harness, or behaviour that cannot be driven from argv (FS/network/env/class).
  BUILD_FAIL         the HARNESS failed to build or produced no output. This is a defect in the measuring device,
                     not evidence about the port -- so it must never be counted as either green or red.

Everything is append-only: ledger.jsonl keeps history, ledger_latest.json is the current view.

USAGE
  python tests/watercup/ledger.py --limit 60 --jobs 8            # measure, skip areas already green & unchanged
  python tests/watercup/ledger.py --only main_desktop_flow2 --force
  python tests/watercup/ledger.py --report                       # current view only, no work
"""
from __future__ import annotations

import concurrent.futures
import hashlib
import json
import os
import re
import struct
import subprocess
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
TESTS = os.path.dirname(HERE)
REPO = os.path.dirname(TESTS)
sys.path.insert(0, TESTS)

import bake_all_oracles as bake  # noqa: E402  (build(), discover(), FX, PYBIN, BIN)


def oracle_env(extra=None) -> dict:
    """Environment for running an oracle script.

    PYTHONIOENCODING/PYTHONUTF8 because an oracle's stdout is a pipe here, and a pipe's encoding is the locale -- cp1252
    on this box. An oracle that prints a verdict containing a non-ASCII character then dies with UnicodeEncodeError, and
    the area is reported as failing while the identical harness-and-oracle pair runs green from a shell. That is what
    bake's bare "<no output>" meant for two areas.
    """
    e = dict(os.environ)
    e["PYTHONIOENCODING"] = "utf-8"
    e["PYTHONUTF8"] = "1"
    if extra:
        e.update(extra)
    return e


def _oracle_argv(script):
    """argv for grading one oracle script.

    -B only: stop Python WRITING __pycache__ next to the oracles, which gives the virus scanner new files to inspect in
    the middle of a 2,500-area sweep.

    -S is NOT used, and it was a trap worth recording: it skips site.py, which also drops the .pth entries, and those are
    how the quarry (C:/Users/eman5/hermes-agent) gets onto sys.path for oracles that import `hermes_cli.config`,
    `hermes_cli.urllib_security` and friends. With -S, ten areas died with ModuleNotFoundError and the recorder scored
    them RECORDED_RED -- a measured 0.018 s/call "win" that silently changed ten verdicts. Speed that changes an answer
    is not speed.
    """
    return [bake.PYBIN, "-B", script]

import _lock  # noqa: E402  (single-writer guard: mutation in place + parallel bake corrupt each other)

LEDGER = os.path.join(REPO, ".testbin", "ledger.jsonl")
VIEW = os.path.join(REPO, ".testbin", "ledger_latest.json")
GATES = os.path.join(HERE, "gates")
FX = bake.FX

VERDICTS = (
    "MEASURED_MATCH", "MEASURED_DIVERGENT", "NON_DISCRIMINATING",
    "FAKE_PORT", "DEAD_PATH", "UNMEASURABLE", "BUILD_FAIL",
)

_SHA_CACHE = {}


def _sha(path: str) -> str:
    """sha256 of a file, memoised on (mtime_ns, size).

    The ledger digests bake_all_oracles.py and ledger.py for EVERY area -- 2,501 times each of the same two files, for an
    answer that cannot change inside one process. Measured saving: 0.63 s -> 0.03 s per full sweep, which is small next
    to a 300-1,900 s wave; it is kept because it is free and exact, not because it is fast. Keying the cache on
    mtime+size keeps it honest if a file is rewritten mid-run (a stale digest could otherwise mark a changed gate green).
    """
    try:
        st = os.stat(path)
    except OSError:
        return "missing"
    key = (path, st.st_mtime_ns, st.st_size)
    hit = _SHA_CACHE.get(key)
    if hit is not None:
        return hit
    h = hashlib.sha256()
    try:
        with open(path, "rb") as fh:
            for chunk in iter(lambda: fh.read(1 << 16), b""):
                h.update(chunk)
    except OSError:
        return "missing"
    digest = h.hexdigest()[:16]
    _SHA_CACHE[key] = digest
    return digest



_SANDBOX_CACHE = {}


def run_bounded(argv, payload, env, timeout):
    """Run a child, or kill its whole TREE and report returncode None.

    subprocess.run(timeout=) does not work here: the venv's python.exe is a LAUNCHER SHIM, so killing it leaves the real
    worker holding the pipe, and communicate() blocks for the full runtime anyway. taskkill /T is the only thing that
    ends the actual process. This file previously had NO timeout at all -- one hanging harness would stall all 2,504
    areas with no verdict.
    """
    p = subprocess.Popen(argv, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=env)
    try:
        o, e = p.communicate(payload, timeout=timeout)
        return subprocess.CompletedProcess(argv, p.returncode, o, e)
    except subprocess.TimeoutExpired:
        subprocess.run(["taskkill", "/F", "/T", "/PID", str(p.pid)], capture_output=True)
        try:
            o, e = p.communicate(timeout=10)
        except subprocess.TimeoutExpired:
            o, e = b"", b""
        return subprocess.CompletedProcess(argv, None, o, e)


_LOCAL = threading.local()   # one host per WORKER THREAD: the ledger grades with a thread pool, and two threads
                             # sharing one pipe would interleave frames and grade the wrong area with the wrong output.

# MODULE-level, not thread-local: disabling the host by setting a thread-local flag left every WORKER thread with the
# host enabled, so a batch graded partly in-process and produced MEASURED_DIVERGENT for areas that pass standalone
# ("AttributeError: 'types.SimpleNamespace' object has no attribute ..."). A verdict that changes between batch and
# standalone is not a verdict, so the switch has to be global.
_HOST_ENABLED = False


def _host_proc():
    """Spawn (or reuse) the persistent oracle host for THIS thread.

    A warm wave costs ~0.13 s/area and the oracle subprocess is ~0.10-0.12 s of it -- nearly all CPython start-up. One
    long-lived worker per thread amortises that: measured 0.496 s/area cold against 0.186 s/area through the host over 40
    areas (2.7x). The host is disposable on purpose: it is the PARENT that owns the timeout, so a hung oracle means this
    host is killed with its tree and the next area gets a fresh one.
    """
    if not _HOST_ENABLED or getattr(_LOCAL, "dead", False):
        return None
    p = getattr(_LOCAL, "proc", None)
    if p is not None and p.poll() is None:
        return p
    try:
        _LOCAL.proc = subprocess.Popen(
            [bake.PYBIN, "-S", "-B", os.path.join(HERE, "oracle_host.py")],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
    except OSError:
        _LOCAL.dead = True
        return None
    return _LOCAL.proc


def _host_kill():
    p = getattr(_LOCAL, "proc", None)
    _LOCAL.proc = None
    _LOCAL.dead = True            # one failure disables the host for this thread; run_bounded is the fallback
    if p is not None:
        subprocess.run(["taskkill", "/F", "/T", "/PID", str(p.pid)], capture_output=True)


def host_grade(oracle, payload, env, timeout):
    """Grade one oracle inside this thread's persistent host.

    Returns a CompletedProcess, or None meaning "the HOST could not be used, fall back to run_bounded". None is never a
    verdict about the area: a transport fault must not be able to darken a gate.
    """
    p = _host_proc()
    if p is None:
        return None
    body = json.dumps({"script": oracle, "payload": payload.decode("utf-8", "replace"), "env": env}).encode("utf-8")
    try:
        p.stdin.write(struct.pack(">I", len(body)) + body)
        p.stdin.flush()
    except (OSError, ValueError):
        _host_kill()
        return None
    box = {}

    def _reader():
        try:
            head = p.stdout.read(4)
            if len(head) < 4:
                box["err"] = "host closed the pipe"
                return
            (n,) = struct.unpack(">I", head)
            box["reply"] = json.loads(p.stdout.read(n).decode("utf-8"))
        except Exception as exc:                     # noqa: BLE001 - any transport fault means 'fall back'
            box["err"] = repr(exc)

    t = threading.Thread(target=_reader, daemon=True)
    t.start()
    t.join(timeout)
    if t.is_alive():
        _host_kill()                                  # hung: kill the tree. The caller re-runs this area cold.
        return subprocess.CompletedProcess([oracle], None, b"", b"host TIMEOUT (killed tree)")
    if "reply" not in box:
        _host_kill()
        return None
    r = box["reply"]
    return subprocess.CompletedProcess([oracle], r.get("rc", 1),
                                       r.get("out", "").encode("utf-8"), r.get("err", "").encode("utf-8"))


def _sandbox_env(area):
    """Return an isolated env for areas whose oracle refuses to grade against the developer's real home.

    Some oracles guard themselves: `HOME == SLERMES_HOME` and that directory exists, else exit 2 with
    "HARNESS-ENV not isolated". That guard is right -- an area that reads the home directory must not be graded
    against mine. But the HARNESS has to run in the same sandbox, otherwise C reads the real home and Python reads
    the fake one and the difference shows up as a port divergence. Measured: 6 of wave 5's 8 "divergences" were
    nothing but this guard firing, reported as `<no output>`.
    """
    key = area
    if key in _SANDBOX_CACHE:
        return _SANDBOX_CACHE[key]
    orc = os.path.join(TESTS, "oracle_" + area + ".py")
    need = False
    try:
        src = open(orc, encoding="utf-8", errors="replace").read()
        # Two wordings seen so far: "HARNESS-ENV not isolated" (exit 2) and "needs SLERMES_HOME/HOME from the
        # runner" (SystemExit). Keying on the first wording alone silently skipped the second, which then surfaced
        # as `<no output>` -- a measuring-device fault dressed as a divergence. Any oracle that names SLERMES_HOME
        # gets the sandbox; both sides then read the same home, which is harmless even if it did not need one.
        need = "SLERMES_HOME" in src
    except OSError:
        need = False
    env = None
    if need:
        home = os.path.join(getattr(bake, "BIN", os.path.join(TESTS, ".testbin")), "home", area)
        # prof/ and prof/sub/ must exist BEFORE the harness runs, not merely by the time the oracle imports: the
        # fixture has "existing subdir" and "tail not on disk" cases whose answers depend on which folders are on
        # disk, and the harness runs first. The oracle creates them at import, which left the harness resolving
        # against a home that lacked them -- one mismatch on w21_context_1bf504 even with the sandbox in place.
        os.makedirs(os.path.join(home, "prof", "sub"), exist_ok=True)
        env = dict(os.environ)
        env["HOME"] = home
        env["SLERMES_HOME"] = home
        env["USERPROFILE"] = home
    _SANDBOX_CACHE[key] = env
    return env


def fingerprint(area: str) -> str:
    """Everything the verdict depends on. A change to ANY of these must invalidate the cached verdict."""
    parts = [area, _sha(os.path.join(FX, area + ".jsonl")),
             _sha(os.path.join(TESTS, "t_port_" + area + ".c")),
             _sha(os.path.join(TESTS, "oracle_" + area + ".py")),
             _sha(os.path.join(TESTS, "bake_all_oracles.py")),
             _sha(os.path.join(HERE, "ledger.py")),
             "|".join(bake.INCLUDES)]
    gate = os.path.join(GATES, area, "gate.json")
    if os.path.isfile(gate):
        try:
            g = json.load(open(gate, encoding="utf-8"))
            for src in g.get("extra_src") or []:
                parts.append(src + ":" + _sha(os.path.join(REPO, src)))
        except (OSError, ValueError):
            parts.append("gate.json:unreadable")
    return hashlib.sha256("\x00".join(parts).encode()).hexdigest()[:20]


def gate_meta(area: str) -> dict:
    gate = os.path.join(GATES, area, "gate.json")
    try:
        return json.load(open(gate, encoding="utf-8"))
    except (OSError, ValueError):
        return {}


def classify_static(area: str) -> tuple[str | None, str]:
    """Structural verdicts that do not need a run: FAKE_PORT and DEAD_PATH.

    FAKE_PORT is the pre-computed-answer shape from audit_precomputed_ports.py -- the body echoes a tab-encoded
    answer or tests the fixture's own state flag, so any fixture suite agrees with it by construction.
    """
    g = gate_meta(area)
    mod = (g.get("py_module") or "").replace("/", os.sep)
    if mod and not os.path.isfile(os.path.join(os.path.dirname(TESTS), mod)):
        cand = os.path.join(os.path.dirname(TESTS), "hermes-agent", mod)
        if not os.path.isfile(cand):
            return "DEAD_PATH", f"py_module not on disk: {g.get('py_module')}"
    for src in g.get("extra_src") or []:
        p = os.path.join(REPO, src)
        if not src.endswith(".c") or not os.path.isfile(p):
            continue
        try:
            body = open(p, encoding="utf-8", errors="replace").read()
        except OSError:
            continue
        if "arg[0] == '1'" in body or "strchr(arg, '\\t')" in body:
            return "FAKE_PORT", f"pre-computed answer read from arg in {src}"
    return None, ""


def run_area(area: str, write: bool) -> dict:
    """Build -> run -> grade, timed per phase. Returns a ledger record."""
    rec: dict = {"area": area, "ts": int(time.time()), "hash": fingerprint(area),
                 "verdict": "UNMEASURABLE", "reason": "", "cases": 0, "mismatches": 0,
                 "secs": {"build": 0.0, "run": 0.0, "oracle": 0.0}}
    fixture = os.path.join(FX, area + ".jsonl")
    if not os.path.isfile(fixture):
        rec["reason"] = "no fixture"
        return rec
    with open(fixture, "rb") as fh:
        cases = fh.read()
    rec["cases"] = cases.count(b"\n")
    t0 = time.time()
    exe, why = bake.build(area)
    rec["secs"]["build"] = round(time.time() - t0, 2)
    if not exe:
        rec["verdict"], rec["reason"] = "BUILD_FAIL", why[:160]
        return rec
    # A harness that reads stdin with fgets(line, sizeof(line)) SILENTLY DROPS any case longer than that buffer: the
    # tail of the line is read as a new "line", fails the '{' check and vanishes. The result used to surface as
    # "case count changed: 15 -> 14", which reads like fixture corruption. Check the arithmetic instead of guessing.
    try:
        _hsrc = open(os.path.join(TESTS, "t_port_" + area + ".c"), encoding="utf-8", errors="replace").read()
        # A harness that echoes the case's own "out" key grades the fixture against itself: the computed value is
        # emitted first, the fixture's recorded value second, and Python's json.loads keeps the last. 1,788 areas had
        # this shape and could not fail on a real divergence. Refuse to measure such a harness rather than trust it.
        _flat = False
        try:
            _first = next((l for l in cases.decode("utf-8", "replace").split("\n") if l.strip()), "")
            _fd = json.loads(_first)
            _flat = isinstance(_fd, dict) and "out" in _fd and "in" not in _fd
        except (StopIteration, ValueError):
            _flat = False
        if _flat and "json_object_size(in)" in _hsrc and '!strcmp(k, "out")' not in _hsrc:
            rec["verdict"] = "BUILD_FAIL"
            rec["reason"] = ("harness echoes the case's own \"out\" key: the oracle would compare the fixture to "
                             "itself (add !strcmp(k, \"out\") to the echo skip)")
            return rec
        _m = re.search(r"char\s+line\s*\[\s*(\d+)\s*\]", _hsrc)
        if _m:
            _cap = int(_m.group(1))
            _maxcase = max((len(l) for l in cases.split(b"\n")), default=0)
            if _maxcase >= _cap - 1:
                rec["verdict"] = "BUILD_FAIL"
                rec["reason"] = (f"fixture case is {_maxcase} B but the harness reads with fgets into a {_cap} B buffer: "
                                 f"that case is dropped before it is measured")
                return rec
    except OSError:
        pass
    t0 = time.time()
    # Start in the PRISTINE environment. Some areas deliberately measure it: w21_*`env_probe` and
    # w22_toolscache's `home_env` assert exactly that SLERMES_HOME is unset and differs from HOME, so handing them a
    # sandbox flips a correct answer into a false divergence. A source-grep heuristic did precisely that to 8 areas in
    # wave 5b. Isolation is now granted only to an oracle that REFUSES to run without it, detected by running it.
    _env = None
    # A fixture that names $HOME was RECORDED against an isolated home directory, so grading it against the real one
    # measures the recorder's machine instead of the port. Isolation here is decided by the DATA plus the oracle
    # naming SLERMES_HOME, which is tighter than either alone: w21_context_1bf504 graded 19 "divergences" that were
    # all this, while the w21_*env_probe areas (whose whole point is that SLERMES_HOME is UNSET) keep a pristine
    # environment because their fixtures carry no $HOME placeholder.
    if b"$HOME" in cases:
        _orc_src = ""
        try:
            _orc_src = open(os.path.join(TESTS, "oracle_" + area + ".py"), encoding="utf-8", errors="replace").read()
        except OSError:
            pass
        if "SLERMES_HOME" in _orc_src:
            _env = _sandbox_env(area)
    out = run_bounded([exe], cases, _env, 120)
    rec["secs"]["run"] = round(time.time() - t0, 2)
    if out.returncode is None:
        # A hanging harness used to stall the WHOLE sweep: there was no timeout anywhere in this file, so one blocked
        # child meant 2,504 areas silently never finished. Name it, and move on.
        rec["verdict"], rec["reason"] = "BUILD_FAIL", "harness TIMEOUT (killed tree)"
        return rec
    if out.returncode != 0 or not out.stdout.strip():
        rec["verdict"], rec["reason"] = "BUILD_FAIL", f"harness produced nothing (rc={out.returncode})"
        return rec
    if cases.count(b"\n") != out.stdout.count(b"\n"):
        rec["verdict"] = "BUILD_FAIL"
        rec["reason"] = f"case count changed: {cases.count(chr(10).encode())} -> {out.stdout.count(chr(10).encode())}"
        return rec
    # NEVER overwrite a fixture with the output of a run that is about to grade red. Doing that once destroyed a
    # good plugin_revive fixture (163 valid cases -> harness output in the wrong schema) and the loss was invisible
    # because the next run "just" reported BUILD_FAIL. Write only what has been shown to be acceptable.
    _grade_first = os.path.join(TESTS, "oracle_" + area + ".py")
    _writable = write
    if write and os.path.isfile(_grade_first):
        _probe = host_grade(_grade_first, out.stdout, _env, 180) or run_bounded(_oracle_argv(_grade_first), out.stdout, _env, 180)
        _writable = _probe.returncode == 0
        if not _writable:
            rec["write_refused"] = "run grades red; fixture left untouched"
    if _writable:
        with open(fixture, "wb") as fh:
            fh.write(out.stdout)
    oracle = os.path.join(TESTS, "oracle_" + area + ".py")
    if not os.path.isfile(oracle):
        rec["verdict"], rec["reason"] = "UNMEASURABLE", "no oracle"
        return rec
    t0 = time.time()
    # The oracle must be graded under the SAME environment the harness ran in. Handing the sandbox to the harness
    # and the real home to the oracle compares two different homes and reports the difference as a port divergence.
    grade = host_grade(oracle, out.stdout, _env, 180) or run_bounded(_oracle_argv(oracle), out.stdout, _env, 180)
    # The oracle refused because it needs an isolated HOME, not because the port diverged. Only THIS signal earns a
    # sandbox -- and then the harness is re-run under it too, since grading a sandboxed Python against a harness that
    # read the real home manufactures a divergence (measured earlier on w22_ffmpegutil: C returned a literal
    # "$SLERMES_HOME\..." against Python's expanded path).
    if grade.returncode != 0:
        _blob = (grade.stderr or b"") + (grade.stdout or b"")
        if b"not isolated" in _blob or b"needs SLERMES_HOME" in _blob or b"SLERMES_HOME/HOME" in _blob:
            _env = _sandbox_env(area)
            if _env:
                _out2 = run_bounded([exe], cases, _env, 120)
                if _out2.returncode == 0 and _out2.stdout.strip():
                    out = _out2
                    rec["env"] = "sandbox"
                    grade = host_grade(oracle, out.stdout, _env, 180) or run_bounded(_oracle_argv(oracle), out.stdout, _env, 180)
    rec["secs"]["oracle"] = round(time.time() - t0, 2)
    # Several oracles print their summary to stderr, so a stdout-only tail reduced a green to "<no output>" and hid
    # what was actually graded.
    _both = ((grade.stdout or b"") + (grade.stderr or b"")).decode("utf-8", "replace").strip()
    _lines = _both.splitlines() or ["<no output>"]
    # Prefer the summary line. Live modules can raise from an atexit callback AFTER the oracle has graded
    # (tui_gateway/server.py references an undefined _flush_sessions_before_exit), and that noise was becoming the
    # reported reason for a perfectly good green.
    _summ = [l for l in _lines if re.search(r"\d+\s+cases", l)]
    tail = (_summ or _lines)[-1]
    # Graders print the DIVERGENCE to stderr and only a count to stdout. Reading stdout alone reduced every red to
    # "1 mismatches" and hid which case differed -- the stderr line is the whole diagnosis (it is how
    # delegation_pins turned out to be a harness shim returning "" where Python's fake returns "1").
    err = [l for l in grade.stderr.decode("utf-8", "replace").splitlines() if "MISMATCH" in l]
    # "0 cases, 0 mismatches" is rc=0 and is NOT parity: it certifies nothing. Two areas
    # (context_flow, shared_metrics_contract) reported exactly that on an empty run, and a fixture seeded for them would
    # have turned a gate that measures nothing into a green row. Zero graded cases is a broken measuring device.
    # Parse BOTH streams: several oracles print their summary to STDERR, and reading stdout alone reported five good
    # areas (w5_ws, w34_computehos, w32_methodscon_p1/p2, w6_server) as "graded no cases" when they graded 28, 40+.
    _streams = ((grade.stdout or b"") + (grade.stderr or b"")).decode("utf-8", "replace")
    _m = re.search(r"(\d+)\s+cases", _streams)
    _cases = int(_m.group(1)) if _m else None
    rec["cases"] = _cases or 0
    if grade.returncode == 0 and (_cases == 0 or _cases is None):
        rec["verdict"] = "BUILD_FAIL"
        rec["reason"] = f"oracle graded no cases ({tail[:90]})"
        return rec
    if grade.returncode == 0:
        rec["verdict"], rec["reason"] = "MEASURED_MATCH", tail[:120]
    else:
        rec["verdict"], rec["reason"] = "MEASURED_DIVERGENT", (err[0] if err else tail)[:300]
        rec["mismatches"] = max(1, len(err))
    return rec


def load_view() -> dict:
    try:
        return json.load(open(VIEW, encoding="utf-8"))
    except (OSError, ValueError):
        return {}


def main() -> int:
    args = sys.argv[1:]
    write = "--write" in args
    force = "--force" in args
    report = "--report" in args
    # The persistent oracle host is OPT-IN until verify_oracle_host.py reports every sampled area identical to a fresh
    # interpreter. It was 2.7x faster on the oracle stage (0.496 -> 0.186 s/area over 40 areas) and it CHANGED 58 of 150
    # verdicts, which is the one thing a measuring instrument must never do. --no-host is kept as the explicit A/B side.
    global _HOST_ENABLED
    _HOST_ENABLED = "--host" in args and "--no-host" not in args
    if not _HOST_ENABLED:
        _LOCAL.dead = True          # belt and braces for the main thread
    only = []
    limit = None
    offset = 0
    jobs = 1
    for i, a in enumerate(args):
        if a == "--only" and i + 1 < len(args):
            # Repeatable, and EXACT when the name exists: `--only A --only B` used to keep only B, and a substring match
            # turned "audit" into the phantom area w22_audit_b943f2 -- a red that belonged to a different area.
            only.append(args[i + 1])
        if a == "--limit" and i + 1 < len(args):
            limit = int(args[i + 1])
        if a == "--offset" and i + 1 < len(args):
            offset = int(args[i + 1])
        if a == "--jobs" and i + 1 < len(args):
            jobs = max(1, int(args[i + 1]))

    if not report and not _lock.acquire("ledger"):
        return 2
    try:
        return _run(args, write, force, report, only, limit, offset, jobs)
    finally:
        if not report:
            _lock.release()


def _run(args, write, force, report, only, limit, offset, jobs) -> int:
    view = load_view()
    if report:
        from collections import Counter
        c = Counter(v.get("verdict") for v in view.values())
        print(f"areas in ledger: {len(view)}")
        for k in VERDICTS:
            if c.get(k):
                print(f"  {k:20s} {c[k]}")
        return 0

    names = bake.discover()
    if only:
        exact = set(only) & set(names)
        wanted = exact if exact else set()
        rest = [o for o in only if o not in exact]
        names = [n for n in names if n in wanted or any(o in n for o in rest)]
    if offset:
        names = names[offset:]
    if limit:
        names = names[:limit]

    todo: list[str] = []
    skipped = 0
    for n in names:
        prev = view.get(n)
        if prev and not force and prev.get("verdict") == "MEASURED_MATCH" and prev.get("hash") == fingerprint(n):
            skipped += 1
            continue
        todo.append(n)
    print(f"areas selected: {len(names)}  cached-green: {skipped}  to run: {len(todo)}  jobs: {jobs}")

    os.makedirs(bake.BIN, exist_ok=True)
    bake.symbol_index()  # warm the cache once, before threads read it

    t0 = time.time()
    records: list[dict] = []
    if jobs == 1:
        for n in todo:
            r = run_area(n, write)
            records.append(r)
            print(f"  {r['verdict']:19s} {n:44s} {r['reason'][:60]}")
    else:
        with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as pool:
            futures = {pool.submit(run_area, n, write): n for n in todo}
            for fut in concurrent.futures.as_completed(futures):
                r = fut.result()
                records.append(r)
                print(f"  {r['verdict']:19s} {r['area']:44s} {r['reason'][:60]}")
    elapsed = time.time() - t0

    os.makedirs(os.path.dirname(LEDGER), exist_ok=True)
    with open(LEDGER, "a", encoding="utf-8", newline="\n") as fh:
        for r in records:
            fh.write(json.dumps(r, sort_keys=True) + "\n")
    for r in records:
        view[r["area"]] = r
    with open(VIEW, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(view, fh, indent=0, sort_keys=True)

    from collections import Counter
    c = Counter(r["verdict"] for r in records)
    per_area = elapsed / max(1, len(records))
    build_s = sum(r["secs"]["build"] for r in records)
    print(f"\nran {len(records)} area(s) in {elapsed:.1f}s ({per_area:.2f}s/area), skipped {skipped} cached-green")
    print("  " + "  ".join(f"{k}={v}" for k, v in sorted(c.items())))
    print(f"  phase share: build {build_s:.0f}s CPU over {elapsed * max(1, jobs):.0f}s of worker-wall "
          f"({100.0 * build_s / max(1e-9, elapsed * max(1, jobs)):.0f}%)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
