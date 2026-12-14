#!/usr/bin/env python3
"""oracle_host.py -- run MANY oracle scripts inside ONE interpreter.

Why this exists: a warm ledger wave costs ~0.13 s per area and the oracle subprocess alone is ~0.10-0.12 s of it,
nearly all of it CPython start-up (measured floor on this box: 0.203 s for `python -c pass`, 0.114 s with -S; the
docs put CPython start-up at 8-100 ms depending on OS and .pth files). Spawning one interpreter per area therefore
spends almost the whole sweep doing nothing. The published test tooling settled on the same answer: pytest-xdist
keeps workers alive across files, and pytest-gremlins' PersistentWorkerPool says subprocess overhead dominates
execution time. This is that pattern, kept deliberately small.

Protocol: length-prefixed JSON frames on the real stdin/stdout. The oracle's own stdout is redirected to a StringIO
inside run_one(), so it cannot corrupt the frame stream.

    request  = {"script": "<abs path>", "payload": "<utf-8 text>", "env": {...}|null}
    response = {"rc": int, "out": "<text>", "err": "<text>"}

Isolation, because a verdict that changes when batched is not a verdict:
  * every module the oracle imports is unloaded again (sys.modules diff), so one oracle's stubbed dependencies (several
    of them replace hermes_cli.* with fakes) cannot leak into the next,
  * sys.path, os.environ and the cwd are snapshotted and restored,
  * the oracle runs with run_name="__main__", the same as `python script.py`, and SystemExit becomes rc.

A hung oracle hangs this worker -- the PARENT owns the timeout and kills the whole tree, exactly as ledger.run_bounded
already does for a subprocess. Never run an unbounded request against this host.
"""
import io
import json
import os
import runpy
import struct
import sys
import traceback

_REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
_PROJECT_ROOTS = (_REPO + os.sep, r"C:\Users\eman5\hermes-agent" + os.sep)
# Top-level names that exist only in the project/quarry (they may be namespace packages with no __file__).
_PROJECT_TOP = {"hermes_cli", "hermes", "gateway", "persistence", "agent", "cron", "cli", "tools",
                "providers", "slermes", "tests"}


class _Sink(io.TextIOWrapper):
    """Stand-in for sys.stdout/sys.stderr: real enough that `sys.stdout.reconfigure(encoding=...)` works, which almost
    every oracle calls at import time. Plain StringIO has no reconfigure() and would kill those oracles here only."""

    def __init__(self):
        self._raw = io.BytesIO()
        super().__init__(self._raw, encoding="utf-8", errors="replace", newline="", write_through=True)

    def getvalue(self):
        self.flush()
        return self._raw.getvalue().decode("utf-8", "replace")


def run_one(script, payload, env=None):
    before_mods = set(sys.modules)
    before_path = list(sys.path)
    before_env = dict(os.environ)
    before_cwd = os.getcwd()
    in_backup, out_backup, err_backup = sys.stdin, sys.stdout, sys.stderr
    out, err = _Sink(), _Sink()
    rc = 0
    try:
        if env is not None:
            # The ledger hands EACH area its own environment (some oracles refuse to grade against the developer's real
            # home and get a sandbox instead), so the request carries it and the host applies it for that run only.
            os.environ.clear()
            os.environ.update(env)
        raw_in = io.BytesIO(payload.encode("utf-8"))
        sys.stdin = io.TextIOWrapper(raw_in, encoding="utf-8", errors="replace", newline="")
        sys.stdout, sys.stderr = out, err
        try:
            runpy.run_path(script, run_name="__main__")
        except SystemExit as exc:
            code = exc.code
            rc = 0 if code is None else (code if isinstance(code, int) else 1)
        except BaseException:
            rc = 1
            err.write(traceback.format_exc())
    finally:
        sys.stdin, sys.stdout, sys.stderr = in_backup, out_backup, err_backup
        for name in set(sys.modules) - before_mods:
            # Unload ONLY project modules. Deleting everything new broke 58 of 150 areas against their standalone
            # verdicts with "ImportError: cannot import name 'singledispatch' from '<unknown>'": an oracle that imports
            # functools lazily left a half-initialised entry behind, and removing it made the NEXT area re-import a
            # module whose objects were still referenced. Standard library state is not the leak worth containing --
            # the leak is the quarry modules and the stubs oracles install under hermes_cli.* -- so keep stdlib/site.
            mod = sys.modules.get(name)
            origin = getattr(mod, "__file__", None) or ""
            if origin.startswith(_PROJECT_ROOTS) or (not origin and name.split(".")[0] in _PROJECT_TOP):
                del sys.modules[name]
        sys.path[:] = before_path
        os.environ.clear()
        os.environ.update(before_env)
        try:
            os.chdir(before_cwd)
        except OSError:
            pass
    return rc, out.getvalue(), err.getvalue()


def _read_frame(stream):
    head = stream.read(4)
    if len(head) < 4:
        return None
    (n,) = struct.unpack(">I", head)
    body = stream.read(n)
    if len(body) < n:
        return None
    return json.loads(body.decode("utf-8"))


def _write_frame(stream, obj):
    body = json.dumps(obj).encode("utf-8")
    stream.write(struct.pack(">I", len(body)))
    stream.write(body)
    stream.flush()


def main():
    real_in, real_out = sys.stdin.buffer, sys.stdout.buffer
    while True:
        req = _read_frame(real_in)
        if req is None:
            return 0
        rc, out, err = run_one(req["script"], req.get("payload", ""), req.get("env"))
        _write_frame(real_out, {"rc": rc, "out": out, "err": err})


if __name__ == "__main__":
    sys.exit(main())
