#!/usr/bin/env python3
"""twin_server.py -- one Python process for every twin in a fleet run.

The water-cup runner spawns a fresh interpreter per gate. Measured on this box,
a bare spawn is 0.05s and a spawn that imports the quarry's module tree is
0.3-0.6s, so a 6,231-gate fleet pays tens of minutes just starting Python to ask
one question and exit. None of that is work; it is process setup.

This server is that question-answering loop kept alive. It reads requests on
stdin, imports each twin ONCE (module cache keyed by path), runs the input walk,
and writes the cups back. Same isolation contract as _twin_driver.py in one
respect that matters: a twin that kills the interpreter takes the server with it,
and the caller notices the EOF and restarts (or falls back to the isolated
driver for that gate).

Protocol (tab separated, one request per line):
    <gate>\t<twin.py path>\t<inputs JSON array>
Response, one line per request, in order:
    <gate>\t{"cups": [...]}      or      <gate>\t{"error": "..."}

stdin is fully buffered so a batch is parsed before the first twin runs: a gate
that wedges cannot stall the requests already queued behind it in the same batch.
"""
import json
import importlib.util
import os
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
HERE = os.path.dirname(os.path.abspath(__file__))
BUILD = os.path.join(HERE, "build")

# The sandbox must be installed BEFORE any quarry module is imported, exactly as
# wc_run.py does it, or a twin reads the operator's real home.
if not os.environ.get("WATERCUP_REAL_HERMES_HOME"):
    home = os.path.join(BUILD, "home_watercup")
    os.makedirs(home, exist_ok=True)
    os.environ["SLERMES_HOME"] = home
    os.environ["HERMES_HOME"] = home
os.environ.setdefault("WATERCUP_NO_BROWSER", "1")

for p in (REPO, HERE, os.environ.get("HERMES_QUARRY") or os.path.join(REPO, "..", "hermes-agent")):
    if p and p not in sys.path:
        sys.path.insert(0, p)

sys.path.insert(0, HERE)
import browser_guard  # noqa: F401
try:
    import watercup_guard  # noqa: F401
    watercup_guard.install()
except Exception:
    pass

_MOD_CACHE = {}


try:
    from watercup_twin_runtime import PyTargetGone, PyNotComparable
except Exception:  # pragma: no cover - the runtime is always beside this file
    class PyTargetGone(Exception):
        pass

    class PyNotComparable(Exception):
        pass


def _load_twin(path):
    mod = _MOD_CACHE.get(path)
    if mod is not None:
        return mod
    spec = importlib.util.spec_from_file_location("wc_twin_%d" % len(_MOD_CACHE), path)
    mod = importlib.util.module_from_spec(spec)
    os.environ.setdefault("WATERCUP_TWIN_PATH", path)
    spec.loader.exec_module(mod)
    _MOD_CACHE[path] = mod
    return mod


def _cups(mod, inputs):
    twin = getattr(mod, "_t", None)
    if twin is not None:
        out = twin.run(inputs)
    else:
        out = mod.run(inputs)
    if isinstance(out, str):
        return [out] * len(inputs)
    return list(out)


def _answer(gate, twin_path, inputs_json, cup_label=None):
    try:
        inputs = json.loads(inputs_json)
    except ValueError as exc:
        return {"error": "bad inputs: %s" % exc}
    try:
        tw = _load_twin(twin_path)
        # The cup seed is the harness's WCUP_BEGIN label. wc_run sets it from the
        # harness source; this server did not, so 6,185 gates compared cups seeded
        # with different labels and could only ever answer MISMATCH.
        if cup_label:
            inst = getattr(tw, "_t", None)
            if inst is not None:
                inst._cup_label = cup_label
        # Branch handoff, mirroring wc_run._harness_branch and
        # _twin_driver.py: a harness folding WCUP_BRANCH(<const>)
        # into its cup needs the twin to fold the same branch.
        try:
            import re as _re
            _harness = os.path.join(os.path.dirname(os.path.abspath(twin_path)),
                                     "harness.c")
            with open(_harness, errors="replace") as _fh:
                _src = _fh.read()
            _m = _re.search(r"WCUP_BRANCH\(([^)]*)\)", _src)
            if _m:
                _expr = _m.group(1).strip()
                _br = (True if _expr in ("1", "true", "TRUE")
                       else False if _expr in ("0", "false", "FALSE") else None)
                if _br is not None:
                    _inst = getattr(tw, "_t", None)
                    if _inst is not None:
                        _inst._branch = _br
        except Exception:
            pass
        cups = _cups(tw, inputs)
        # Ship which inputs the LIVE function raised on. A fixture that raises on every
        # input hashes to one constant cup, and without this the caller cannot tell that
        # from "the twin never saw the input" -- it reports TWIN BLIND or, worse,
        # NON-DISCRIMINATING. _twin_driver.py already ships it; this path did not.
        inst = getattr(tw, "_t", None)
        return {"cups": cups,
                "shape": getattr(inst, "last_value_type", None) if inst is not None else None,
                "case_errors": list(getattr(inst, "last_case_errors", []) or [])}
    except PyNotComparable as exc:
        # The gate cannot measure a value here; that is a gate defect.
        return {"defect": str(exc)}
    except PyTargetGone as exc:
        # Not a port defect and not a gate defect: the quarry deleted the target.
        return {"gone": str(exc)}
    except Exception as exc:
        return {"error": "%s: %s" % (type(exc).__name__, exc)}


def run_stream(stdin, stdout):
    """stdin/stdout mode: one request per line, answered as it arrives."""
    for line in stdin:
        line = line.rstrip("\n")
        if not line:
            continue
        parts = line.split("\t")
        if len(parts) != 3:
            continue
        body = _answer(parts[0], parts[1], parts[2])
        stdout.write("%s\t%s\n" % (parts[0], json.dumps(body)))
        stdout.flush()


def run_batch(req_path, res_path):
    """Answer a whole chunk of gate requests in one interpreter."""
    with open(req_path, encoding="utf-8") as fh:
        requests = []
        for line in fh:
            line = line.rstrip("\n")
            if not line:
                continue
            parts = line.split("\t")
            if len(parts) == 3:
                requests.append((parts[0], parts[1], None, parts[2]))
            elif len(parts) == 4:
                # gate, twin, cup label (WCUP_BEGIN from the harness), inputs json
                requests.append((parts[0], parts[1], parts[2], parts[3]))
    with open(res_path, "w", encoding="utf-8", newline="\n") as out:
        for gate, twin_path, cup_label, inputs_json in requests:
            out.write("%s\t%s\n" % (gate, json.dumps(
                _answer_guarded(gate, twin_path, inputs_json, cup_label))))
            # Flush PER ANSWER. The caller kills this process at its deadline, and
            # an unflushed buffer means the whole chunk is lost -- measured: a
            # single wedged twin turned 57 of 60 gates into "no answer".
            out.flush()


def _answer_guarded(gate, twin_path, inputs_json, cup_label=None):
    try:
        return _answer(gate, twin_path, inputs_json, cup_label)
    except BaseException as exc:          # a twin may SystemExit; never lose the chunk
        return {"error": "%s: %s" % (type(exc).__name__, exc)}


def main(argv):
    if "--batch" in argv:
        i = argv.index("--batch")
        return run_batch(argv[i + 1], argv[i + 2])
    run_stream(sys.stdin, sys.stdout)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
