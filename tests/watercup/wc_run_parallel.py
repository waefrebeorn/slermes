#!/usr/bin/env python3
"""
wc_run_parallel.py — parallel watercup runner using all CPU cores.

Parallelizes watercup gate compilation+execution across multiple workers.
Uses subprocess calls to wc_run's build_harness/run_harness/run_cup_gate
to avoid import issues with wc_run's dependencies.

Usage:
  python3 tests/watercup/wc_run_parallel.py              # all gates
  python3 tests/watercup/wc_run_parallel.py --max-workers 16
  python3 tests/watercup/wc_run_parallel.py --gap-only    # only gap sentinels
  python3 tests/watercup/wc_run_parallel.py --port-only   # only ported gates
  python3 tests/watercup/wc_run_parallel.py --legacy-only
  python3 tests/watercup/wc_run_parallel.py --json
  python3 tests/watercup/wc_run_parallel.py --dry-run     # just list
"""
import argparse
import concurrent.futures
import hashlib
import json
import os
import subprocess
import sys
import time
from pathlib import Path

os.environ["WATERCUP_NO_BROWSER"] = "1"

# Install browser guard + comprehensive interactive-flow guard BEFORE any LIVE
# module imports. This patches all browser-spawn paths, hermes CLI entry
# points, and web-research tool flows so watercup can never launch a real
# browser, spawn a child process, or touch a live, interactive hermes CLI.
import browser_guard  # noqa: F401
try:
    import watercup_guard  # noqa: F401
    watercup_guard.install()
except Exception:
    pass

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
GATES = os.path.join(HERE, "gates")
BUILD = os.path.join(HERE, "build")
RESULT_FILE = os.path.join(BUILD, "results.jsonl")

# -- Content-keyed verdict cache -------------------------------------------
# A gate's verdict is a pure function of its own inputs (gate.json, harness.c,
# twin.py, extra_src), of the Python reference it twins (upstream drift counts),
# and of the compiled C tree it links. Measured at 7-20 s per gate (per-gate
# subprocess isolation, cold compile), 6,231 port gates cannot finish inside
# `make parity`'s stage timeout -- so the sentinel said "Watercup: unavailable"
# for eleven days and the port's strongest instrument was dead weight. Cache
# the verdict against
# that key: any edit to the gate, its extra sources, any .c/.h in src//lib/, or
# the quarry module changes the key, so a hit can only return a verdict measured
# against the tree that exists NOW. Only GREEN verdicts are cached -- a red or a
# crash is re-measured every time, because a cached "did not run" is not a pass.
# --no-cache forces the full sweep; --single (worker mode) never touches it.
CACHE_FILE = os.path.join(BUILD, "verdict_cache.jsonl")


def _tree_digest():
    """sha256 over (relpath, size, mtime_ns) of every .c/.h under src/ and lib/."""
    h = hashlib.sha256()
    n = 0
    for root in ("src", "lib"):
        for dirpath, dirnames, filenames in os.walk(os.path.join(REPO, root)):
            dirnames[:] = sorted(d for d in dirnames
                                 if d not in (".git", "__pycache__"))
            for fn in sorted(filenames):
                if not fn.endswith((".c", ".h")):
                    continue
                fp = os.path.join(dirpath, fn)
                try:
                    st = os.stat(fp)
                except OSError:
                    continue
                rel = os.path.relpath(fp, REPO).replace(os.sep, "/")
                h.update(("%s|%d|%d" % (rel, st.st_size, st.st_mtime_ns)).encode("utf-8"))
                n += 1
    return "%s:%d" % (h.hexdigest(), n)


_TREE_DIGEST = None


def tree_digest():
    global _TREE_DIGEST
    if _TREE_DIGEST is None:
        _TREE_DIGEST = _tree_digest()
    return _TREE_DIGEST


def gate_key(name, digest=None):
    """Content key for one gate (digest defaults to the process-wide tree digest)."""
    h = hashlib.sha256()
    gd = os.path.join(GATES, name)
    g = {}
    try:
        with open(os.path.join(gd, "gate.json"), "rb") as f:
            raw = f.read()
        h.update(b"gate.json")
        h.update(raw)
        g = json.loads(raw.decode("utf-8", "replace"))
    except Exception:
        pass
    for rel in ("harness.c", "twin.py"):
        fp = os.path.join(gd, rel)
        if os.path.isfile(fp):
            h.update(rel.encode("utf-8"))
            with open(fp, "rb") as f:
                h.update(f.read())
    for rel in g.get("extra_src") or []:
        fp = os.path.join(REPO, rel)
        if os.path.isfile(fp):
            h.update(rel.encode("utf-8"))
            with open(fp, "rb") as f:
                h.update(f.read())
    qmod = g.get("py_module")
    if qmod:
        qp = os.path.join(os.path.dirname(REPO), "hermes-agent", qmod)
        if os.path.isfile(qp):
            h.update(("PY=" + qmod).encode("utf-8"))
            with open(qp, "rb") as f:
                h.update(f.read())
    h.update(("TREE=" + (digest or tree_digest())).encode("utf-8"))
    return h.hexdigest()


def _load_cache():
    """Last-wins map gate -> entry from the append-only cache file."""
    out = {}
    if not os.path.isfile(CACHE_FILE):
        return out
    try:
        with open(CACHE_FILE, encoding="utf-8") as f:
            for line in f:
                line = line.strip()
                if not line:
                    continue
                try:
                    r = json.loads(line)
                except Exception:
                    continue
                if r.get("gate"):
                    out[r["gate"]] = r
    except Exception:
        return {}
    return out


def _cache_append(entry):
    """Append one verdict. Crash-safe: a killed sweep keeps every green so far."""
    try:
        os.makedirs(os.path.dirname(CACHE_FILE), exist_ok=True)
        with open(CACHE_FILE, "a", encoding="utf-8") as f:
            f.write(json.dumps(entry) + "\n")
    except Exception as e:
        print("WARNING: verdict cache append failed: %s" % e, file=sys.stderr)


def _cache_compact(cache):
    """Rewrite the append log as one line per gate (bounded file size)."""
    try:
        os.makedirs(os.path.dirname(CACHE_FILE), exist_ok=True)
        tmp = CACHE_FILE + ".tmp"
        with open(tmp, "w", encoding="utf-8") as f:
            for g in sorted(cache):
                f.write(json.dumps(cache[g]) + "\n")
        os.replace(tmp, CACHE_FILE)
    except Exception as e:
        print("WARNING: verdict cache compact failed: %s" % e, file=sys.stderr)




# Operator-state isolation — see the long note in wc_run.py. Must happen here
# too: this runner imports wc_run inside ProcessPoolExecutor workers, and a
# worker inheriting the real HERMES_HOME would let an estop gate engage the
# operator's actual pause sentinel.
_WC_SANDBOX_HOME = os.path.join(BUILD, "home_watercup")
if not os.environ.get("WATERCUP_REAL_HERMES_HOME"):
    os.makedirs(_WC_SANDBOX_HOME, exist_ok=True)
    os.environ["SLERMES_HOME"] = _WC_SANDBOX_HOME
    os.environ["HERMES_HOME"] = _WC_SANDBOX_HOME


def discover_gates():
    return sorted(
        d for d in os.listdir(GATES)
        if os.path.isfile(os.path.join(GATES, d, "gate.json"))
    )


def run_single_gate(gate_name):
    """Run a single gate by calling wc_run as a subprocess. Returns dict."""
    gd = os.path.join(GATES, gate_name)
    gj = os.path.join(gd, "gate.json")

    _t_start = time.time()
    result = {"gate": gate_name, "ok": False, "mismatches": 0}

    try:
        gate = json.load(open(gj, encoding="utf-8"))
        result["subsystem"] = gate.get("subsystem", "?")
        result["classification"] = gate.get("classification", "legacy")
    except Exception:
        result["error"] = "malformed gate.json"
        return result

    # PER-GATE SUBPROCESS ISOLATION. The in-process design (this worker
    # importing wc_run and running gates directly) died with the fleet:
    # traced oracle code runs the REAL hermes stack, and its teardown paths
    # call kill(0)/killpg(pgid, SIGTERM) (gateway shutdown, dashboard_procs,
    # verify runner). strace caught a worker child issuing kill(0, SIGTERM)
    # ~3s into a 250-gate run - one group kill murdered the runner, the
    # timeout wrapper, and every sibling worker. The runner docstring once
    # called per-gate subprocesses "not worth it for a ~0.1s/gate fleet";
    # the heavy gateway-booting tail inverts that calculus. Each gate now
    # runs in its own session (start_new_session=True) with a sandbox cwd
    # (handled in --single mode): a gate that group-kills dies alone and is
    # recorded as an error verdict; the pool and the tick survive.
    import subprocess
    import sys as _sys
    per_gate_timeout = float(os.environ.get("WATERCUP_GATE_TIMEOUT", "120"))
    try:
        # Manual Popen instead of subprocess.run(timeout=...): on Windows,
        # run()'s timeout kills only the direct child, then communicate()
        # blocks FOREVER on the stdout pipe when a grandchild (gcc, the
        # Python twin, a spawned server) inherited the handle. Observed:
        # 4 workers wedged 17+ min past a 45s timeout. Kill the whole
        # process TREE on timeout so every pipe handle closes.
        proc = subprocess.Popen(
            [_sys.executable, os.path.abspath(__file__), "--single", gate_name],
            stdout=subprocess.PIPE, stderr=subprocess.PIPE,
            text=True, encoding="utf-8", errors="replace",
            start_new_session=True,
            cwd=REPO,
        )
        try:
            outs, errs = proc.communicate(timeout=per_gate_timeout)
            rc = proc.returncode
        except subprocess.TimeoutExpired:
            if os.name == "nt":
                subprocess.run(["taskkill", "/F", "/T", "/PID", str(proc.pid)],
                               capture_output=True)
            else:
                import signal
                try:
                    os.killpg(proc.pid, signal.SIGKILL)
                except ProcessLookupError:
                    pass
            proc.kill()
            outs, errs = proc.communicate()
            raise
        line = None
        for l in (outs or "").splitlines():
            if l.startswith("@@RESULT@@"):
                line = l[len("@@RESULT@@"):]
        if line:
            res = json.loads(line)
            for k in ("ok", "mismatches", "error", "verdict"):
                if k in res:
                    result[k] = res[k]
            result["lines"] = None
        else:
            result["error"] = "single-mode no result (rc=%d): %s" % (
                rc, (errs or "").strip()[-300:])
    except subprocess.TimeoutExpired:
        result["error"] = "timeout(%ss)" % per_gate_timeout
    except Exception as e:
        result["error"] = "spawn-fail: %s" % (e,)

    # Wall time for THIS gate. Without it a fleet run reports one aggregate
    # number and there is no way to tell a 40s gateway-booting gate from a 0.5s
    # pure function -- so "make it faster" degenerates into guessing.
    result["elapsed"] = round(time.time() - _t_start, 3)
    return result


def run_parallel(selected, max_workers=None, on_result=None, use_cache=True):
    """Run gates in parallel using ProcessPoolExecutor.

    on_result(dict), when given, is called in the MAIN process for every
    verdict as it lands (including wedged-gate timeout verdicts). The fleet
    uses it to stream results.jsonl incrementally: a crash at gate N keeps
    the N-1 verdicts already on disk, and --resume continues from there.
    Before streaming, a cp1252 reader-thread crash at 32% of a fleet run
    discarded ~2000 completed verdicts because results were only written
    at the very end.

    Per-gate timeout (WATERCUP_GATE_TIMEOUT, default 120s) bounds the REPORT:
    a gate that hangs is recorded as a timeout instead of blocking the run
    forever. Generous enough for a cold compile of the largest harnesses
    (~350KB of C), tight enough that a wedged gate surfaces in minutes.

    LIMITATION, stated plainly: a worker blocked inside a C call cannot be
    killed from Python. `future.cancel()` is a no-op once the worker has
    picked the gate up, so a truly wedged worker keeps running until the
    process exits — it just stops blocking the report. A hard guarantee needs
    per-gate subprocess isolation (like run_unit_gate already does for its
    twin), which costs a process spawn per gate and is not worth it for a
    fleet that is ~0.1s/gate when healthy.
    """
    if max_workers is None:
        max_workers = min(os.cpu_count() or 4, 16)

    try:
        per_gate_timeout = float(os.environ.get("WATERCUP_GATE_TIMEOUT", "120"))
    except ValueError:
        per_gate_timeout = 120.0

    # Content-keyed verdict cache (see the note beside CACHE_FILE): a green
    # verdict whose key still matches THIS tree is reused instead of re-run.
    cache = _load_cache() if use_cache else {}
    gate_keys = {}
    cached = []
    if use_cache and selected:
        digest = tree_digest()
        fresh = []
        for g in selected:
            k = gate_key(g, digest)
            gate_keys[g] = k
            ent = cache.get(g) or {}
            if ent.get("ok") and ent.get("key") == k:
                cached.append(ent)
            else:
                fresh.append(g)
        if cached:
            print("  verdict cache: %d gate(s) unchanged and green, %d to run"
                  % (len(cached), len(fresh)), file=sys.stderr, flush=True)
        selected = fresh

    results = []
    total = len(selected)
    done = 0
    start = time.time()
    last_tick = start

    def _record(r):
        results.append(r)
        if on_result is not None:
            try:
                on_result(r)
            except Exception:
                pass  # a broken sink must never kill the fleet
        # Record greens against the key they were measured under. Appended one
        # line at a time so a killed sweep keeps every verdict it earned.
        if use_cache and r.get("ok") and not r.get("cached"):
            k = gate_keys.get(r.get("gate"))
            if k:
                ent = {"gate": r["gate"], "key": k, "ok": True,
                       "mismatches": r.get("mismatches", 0),
                       "classification": r.get("classification", "legacy"),
                       "ts": time.strftime("%Y-%m-%dT%H:%M:%S")}
                cache[r["gate"]] = ent
                _cache_append(ent)

    # A cached verdict is still a verdict for THIS run: emit it so
    # results.jsonl describes the whole selected set, and mark it so nobody
    # mistakes a reuse for a fresh measurement.
    for ent in cached:
        _record({"gate": ent["gate"], "ok": True,
                 "mismatches": ent.get("mismatches", 0),
                 "classification": ent.get("classification", "legacy"),
                 "cached": True})

    # Managed manually rather than via `with`: the context manager calls
    # shutdown(wait=True) on exit, which blocks until every in-flight gate
    # finishes. A wedged worker would then hold the run for its full duration
    # (measured: 66s for 4 gates on 2 workers with a 3s timeout) even though
    # the report is already complete. Shutdown explicitly instead.
    executor = concurrent.futures.ProcessPoolExecutor(max_workers=max_workers)
    abandoned = False
    try:
        # Bounded submission: submitting all 22k futures up front queues them
        # all in memory. Keep a window of ~4x workers in flight instead.
        window = max_workers * 4
        pending = {}
        it = iter(selected)

        def _submit_more():
            while len(pending) < window:
                try:
                    name = next(it)
                except StopIteration:
                    return
                pending[executor.submit(run_single_gate, name)] = name

        _submit_more()
        while pending:
            # Wait for the earliest-finishing future, bounded per gate.
            finished, _ = concurrent.futures.wait(
                pending, timeout=per_gate_timeout,
                return_when=concurrent.futures.FIRST_COMPLETED)

            if not finished:
                # Nothing completed inside the window: every in-flight gate is
                # wedged. Record them, drop the queued ones, stop waiting.
                wedged = len(pending)
                for fut, name in list(pending.items()):
                    _record({
                        "gate": name, "ok": False,
                        "error": "TIMEOUT after %.0fs (worker wedged)" % per_gate_timeout,
                    })
                    fut.cancel()
                    done += 1
                pending.clear()
                abandoned = True
                print("  WARNING: %d gate(s) timed out; abandoning them" % wedged,
                      file=sys.stderr)
                break

            for fut in finished:
                name = pending.pop(fut)
                try:
                    _record(fut.result())
                except Exception as e:
                    _record({"gate": name, "ok": False, "error": str(e)})
                done += 1
                now = time.time()
                if done % 100 == 0 or done == total or now - last_tick >= 60:
                    last_tick = now
                    elapsed = now - start
                    rate = done / elapsed if elapsed > 0 else 0
                    print(f"  progress: {done}/{total} gates ({100*done/total:.0f}%, {rate:.2f} gates/s)", file=sys.stderr, flush=True)
            _submit_more()
    finally:
        # wait=False: do not block on wedged workers. cancel_futures drops
        # anything still queued. Workers blocked in a C call cannot be killed
        # from Python, so they die with the process.
        executor.shutdown(wait=not abandoned, cancel_futures=abandoned)

    elapsed = time.time() - start
    rate = (len(results) / elapsed) if elapsed > 0 else 0
    print(f"  completed {len(results)} gates in {elapsed:.1f}s ({rate:.0f} gates/s)", file=sys.stderr)
    if use_cache:
        _cache_compact(cache)
    return results


def _load_verdicts():
    """Last-wins map gate -> verdict dict from results.jsonl ({} if absent)."""
    out = {}
    if os.path.isfile(RESULT_FILE):
        with open(RESULT_FILE, encoding="utf-8") as f:
            for line in f:
                line = line.strip()
                if not line:
                    continue
                try:
                    r = json.loads(line)
                except Exception:
                    continue
                g = r.get("gate")
                if g:
                    out[g] = r
    return out


_VERDICT_CODES = (
    ("PY TARGET GONE:", "PY_TARGET_GONE"),
    ("GATE DEFECT:", "GATE_DEFECT"),
    ("NON-DISCRIMINATING:", "NON_DISCRIMINATING"),
    ("TWIN BLIND:", "TWIN_BLIND"),
    ("PORT BLIND:", "PORT_BLIND"),
    ("TIMEOUT:", "TIMEOUT"),
    ("BUILD FAIL", "BUILD_FAIL"),
    ("cup mismatch", "MISMATCH"),
    ("CUP MISMATCH", "MISMATCH"),
)


def _verdict_code(lines):
    """Short machine-readable reason a gate is red.

    The full sentence lives in the runner output; what the results file keeps is
    this code, so a census can tell a device defect from a port divergence
    without re-running 6,000 gates. Before this, every red gate persisted as
    "ok": false and nothing else.
    """
    for line in (lines or []):
        for prefix, code in _VERDICT_CODES:
            if prefix in line:
                return code
    return None


def _write_verdict_line(f, r):
    # Keep the REASON a gate is red. Without it, a harness that cannot compile
    # (mismatches 0, no verdict) and a port that answers wrong (mismatches N)
    # both persist as "ok": false and no reader can tell a device defect from a
    # divergence -- the census then re-debugs builds that simply needed a fix.
    rec = {
        "ok": r["ok"],
        "gate": r["gate"],
        "mismatches": r.get("mismatches", 0),
        "classification": r.get("classification", "legacy"),
    }
    if r.get("verdict"):
        rec["verdict"] = r["verdict"]
    if r.get("error"):
        rec["error"] = str(r["error"])[:300]
    if r.get("cached"):
        rec["cached"] = True
    f.write(json.dumps(rec) + "\n")
    f.flush()


def main():
    parser = argparse.ArgumentParser(description="Parallel watercup runner")
    parser.add_argument("gates", nargs="*", help="gate names (default: all)")
    parser.add_argument("--max-workers", type=int, default=None)
    parser.add_argument("--gap-only", action="store_true")
    parser.add_argument("--port-only", action="store_true")
    parser.add_argument("--legacy-only", action="store_true")
    parser.add_argument("--json", action="store_true")
    parser.add_argument("--dry-run", action="store_true")
    parser.add_argument("--no-write", action="store_true", help="don't write results.jsonl")
    parser.add_argument("--no-cache", action="store_true",
                        help="ignore the content-keyed verdict cache and re-run every selected gate")
    parser.add_argument("--resume", action="store_true",
                        help="skip gates that already have a verdict in results.jsonl")
    parser.add_argument("--retry-failed", action="store_true",
                        help="re-run only gates whose latest verdict failed; new verdicts supersede old ones")
    parser.add_argument("--informative", action="store_true",
                        help="only gates whose fixture can discriminate (fixture_quality: substantive inputs)")
    parser.add_argument("--single", metavar="GATE", help=argparse.SUPPRESS)
    args = parser.parse_args()

    if args.single:
        # Per-gate subprocess mode: the parent worker spawned us in a fresh
        # session; run ONE gate with a sandbox cwd and print JSON. Any
        # kill(0)/killpg from traced code dies with this process alone.
        import tempfile, shutil, traceback, json as _json
        gate = args.single
        sandbox = os.path.join(
            tempfile.gettempdir(),
            "watercup_sandbox_%d_%s" % (os.getpid(), gate),
        )
        shutil.rmtree(sandbox, ignore_errors=True)
        os.makedirs(sandbox, exist_ok=True)
        res = {"gate": gate, "ok": False, "mismatches": 0, "error": None}
        prev_cwd = os.getcwd()
        try:
            os.chdir(sandbox)
            sys.path.insert(0, HERE)
            import wc_run
            gd = os.path.join(GATES, gate)
            gj = os.path.join(gd, "gate.json")
            g = _json.load(open(gj, encoding="utf-8"))
            res["subsystem"] = g.get("subsystem", "?")
            res["classification"] = g.get("classification", "legacy")
            kind = g.get("kind", "cup")
            if kind == "unit":
                fail, lines = wc_run.run_unit_gate(gd, g, verbose=False)
            else:
                fail, lines = wc_run.run_cup_gate(gd, g, verbose=False)
            res["ok"] = (fail == 0)
            res["mismatches"] = fail
            res["verdict"] = _verdict_code(lines)
        except SystemExit as e:
            res["error"] = "SystemExit(%s)" % (e.code,)
        except BaseException:
            res["error"] = traceback.format_exc()[-800:]
        finally:
            os.chdir(prev_cwd)
            shutil.rmtree(sandbox, ignore_errors=True)
        print("@@RESULT@@" + _json.dumps(res))
        return 0

    all_gates = discover_gates()
    selected = args.gates if args.gates else all_gates

    # Reject unknown gate names BEFORE the empty-selection guard. Otherwise a
    # typo'd name survives into `selected`, the guard never fires, and the bogus
    # gate is executed and reported as an ordinary failing gate (exit 1) —
    # indistinguishable from a real divergence.
    if args.gates:
        unknown = [g for g in args.gates if g not in set(all_gates)]
        if unknown:
            print("ERROR: unknown gate name(s): %s" % ", ".join(unknown[:10]),
                  file=sys.stderr)
            print("  run --list via wc_run.py to see valid names", file=sys.stderr)
            return 2
        selected = [g for g in selected if g in set(all_gates)]

    if args.gap_only:
        selected = [g for g in selected if g.startswith("real__")]
    elif args.port_only:
        selected = [g for g in selected if g.startswith("port__")]
    elif args.legacy_only:
        selected = [g for g in selected if not g.startswith(("port__", "real__", "part__"))]

    # --informative: 5,702 of the 6,231 port gates feed placeholder values
    # ("hello", "", "test123"), so every cup answers the same and a PASS proves
    # only that the binary ran. Measured with tests/watercup/fixture_quality.py.
    # Those gates are still worth a smoke run now and then (a crash or a link
    # break shows up), but they cannot discriminate a translation, so they are
    # not what a parity stage should spend its minutes on.
    if args.informative:
        try:
            import fixture_quality as _fq
        except ImportError:
            sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
            import fixture_quality as _fq
        classes = _fq.classify_all() if hasattr(_fq, "classify_all") else {}
        keep = {name for name, info in classes.items()
                if str(info.get("class", info.get("quality", ""))).lower().startswith("subst")}
        before = len(selected)
        selected = [g for g in selected if g in keep]
        print("  informative filter: %d of %d selected gate(s) can discriminate"
              % (len(selected), before), file=sys.stderr)

    # Resume / retry-failed selection. Verdicts stream to results.jsonl as
    # they land, so an interrupted fleet continues instead of restarting.
    prior = {}
    if args.resume or args.retry_failed:
        prior = _load_verdicts()
        candidates = list(selected)
        if args.retry_failed:
            selected = [g for g in selected
                        if g in prior and not prior[g].get("ok", False)]
        else:
            selected = [g for g in selected if g not in prior]
        if not selected and candidates and all(g in prior for g in candidates):
            print("All %d selected gate(s) already have verdicts — nothing to do."
                  % len(candidates), file=sys.stderr)
            return 0

    if not selected:
        # FAIL-OPEN BUG (fixed): this used to `return 0` — success. A typo'd gate
        # name, or --port-only over a list with no port__ gates, silently
        # "passed" the parity gate and CI went green having verified nothing.
        # An empty selection is an error, not a pass.
        print("ERROR: no gates selected.", file=sys.stderr)
        if args.gates:
            unknown = [g for g in args.gates if g not in all_gates]
            if unknown:
                print("  unknown gate name(s): %s" % ", ".join(unknown[:10]),
                      file=sys.stderr)
        if args.gap_only or args.port_only or args.legacy_only:
            print("  the %s filter matched none of the %d candidate gate(s)"
                  % (("--gap-only" if args.gap_only else
                      "--port-only" if args.port_only else "--legacy-only"),
                     len(args.gates) if args.gates else len(all_gates)),
                  file=sys.stderr)
        print("  check the name/filter combination, or run --list via wc_run.py",
              file=sys.stderr)
        return 2

    if args.dry_run:
        print(f"Would run {len(selected)} gates")
        for g in selected[:10]:
            print(f"  {g}")
        return 0

    # Same interpreter check wc_run.main() does. Without it this runner emits
    # the cryptic per-gate "No module named 'yaml'" instead of one clear error.
    try:
        import wc_run as _wc_run
        _wc_run._check_interpreter_deps()
    except RuntimeError as e:
        print(str(e), file=sys.stderr)
        return 2
    except ImportError:
        pass  # wc_run not importable yet; run_single_gate will report it

    if not args.json:
        print(f"=== Parallel Water-Cup Runner ===")
        print(f"    gates: {len(selected)}")
        print(f"    workers: {args.max_workers or min(os.cpu_count() or 4, 16)}")
        print()

    # Stream verdicts to disk AS THEY LAND (crash resilience), then normalize
    # the file to last-wins-per-gate at the end. --no-write disables both.
    sink = None
    if not args.no_write:
        os.makedirs(os.path.dirname(RESULT_FILE), exist_ok=True)
        sink = open(RESULT_FILE, "a", encoding="utf-8")

    def _sink(r):
        if sink is not None:
            _write_verdict_line(sink, r)

    try:
        results = run_parallel(selected, max_workers=args.max_workers,
                               on_result=_sink, use_cache=not args.no_cache)
    finally:
        if sink is not None:
            sink.close()

    # Normalize: dedupe last-wins so a --retry-failed verdict supersedes the
    # old one and the walkway's reader sees one authoritative line per gate.
    if not args.no_write:
        merged = _load_verdicts()
        tmp = RESULT_FILE + ".tmp"
        with open(tmp, "w", encoding="utf-8") as f:
            for g in sorted(merged):
                _write_verdict_line(f, merged[g])
        os.replace(tmp, RESULT_FILE)

    # Summary
    total = len(results)
    passing = sum(1 for r in results if r["ok"])
    failing = total - passing
    n_cached = sum(1 for r in results if r.get("cached"))

    # By classification
    by_class = {}
    for r in results:
        cls = r.get("classification", "legacy")
        if cls not in by_class:
            by_class[cls] = {"total": 0, "pass": 0}
        by_class[cls]["total"] += 1
        if r["ok"]:
            by_class[cls]["pass"] += 1

    if args.json:
        print(json.dumps({
            "total": total,
            "passing": passing,
            "failing": failing,
            "by_class": by_class,
            "results": results,
        }, indent=1))
    else:
        print("=" * 60)
        print(f"TOTAL: {total}  PASS: {passing}  FAIL: {failing}")
        if n_cached:
            print(f"  (reused from the content-keyed verdict cache: {n_cached})")
        # Why the reds are red. A gate that could not compile, one whose fixture
        # never reaches the port, and one whose port answers wrong all used to
        # read as the same thing.
        _vb = {}
        for r in results:
            if r.get("ok"):
                continue
            _vb[r.get("verdict") or "UNREPORTED"] = _vb.get(r.get("verdict") or "UNREPORTED", 0) + 1
        if _vb:
            print("By verdict (failing gates):")
            for k, v in sorted(_vb.items(), key=lambda kv: -kv[1]):
                print("  %s: %d" % (k, v))
        print("By classification:")
        for cls in sorted(by_class):
            b = by_class[cls]
            print(f"  {cls}: {b['pass']}/{b['total']} pass")
        if failing == 0:
            print("VERDICT: all cups match LIVE Python")
        else:
            print("VERDICT: water-cup caught divergence(s)")

    return 1 if failing else 0


if __name__ == "__main__":
    sys.exit(main())
