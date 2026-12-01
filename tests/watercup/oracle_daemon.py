#!/usr/bin/env python3
"""oracle_daemon.py -- run many oracles in ONE interpreter instead of one interpreter per area.

The ledger starts a CPython per area just to recompute an answer, and that start is the
whole cost: a trivial oracle takes ~1.2 s, of which ~1.1 s is importing the live reference
(hermes_cli.auth pulls the provider registry, model metadata pulls the catalog, ...). The
answer itself is microseconds. 2 472 areas x one interpreter each is ~50 minutes of pure
startup.

This process pays that import once. It reads requests on stdin, one JSON object per line:

    {"id": <int>, "oracle": "<path to tests/oracle_<area>.py>", "in_b64": "<fixture bytes>"}

and answers with

    {"id": <int>, "rc": <int>, "out_b64": "<oracle stdout+stderr>"}

`rc` is the oracle's own exit code (0 = green). A crashed oracle answers rc=99 with the
traceback in its output, so the caller sees the failure instead of a dead pipe.

Only the oracle's stdin/stdout/argv are redirected; imports it performs stay cached for the
next request, which is the point. os.execv is refused: an oracle that re-execs the venv
(their fallback when an import fails) would otherwise replace this daemon and lose the
remaining work.
"""
from __future__ import annotations

import base64
import importlib.util
import io
import json
import os
import sys
import traceback
from contextlib import suppress


_MISSING = object()


def _mod_attr(mod, name):
    """Read a module attribute without triggering the module's own __getattr__ (or a lazy stub's)."""
    try:
        return object.__getattribute__(mod, name)
    except Exception:                     # noqa: BLE001
        return _MISSING


def _install_guards() -> None:
    """Refuse in-process re-exec: it would replace the daemon mid-batch."""

    def _refuse(*_a, **_k):
        raise RuntimeError("oracle tried to os.exec* inside the daemon")

    os.execv = _refuse           # type: ignore[assignment]
    os.execve = _refuse          # type: ignore[assignment]
    os.execvp = _refuse          # type: ignore[assignment]
    os.execvpe = _refuse         # type: ignore[assignment]


def run_one(path: str, payload: bytes) -> tuple[int, bytes]:
    spec = importlib.util.spec_from_file_location("_oracle_" + str(abs(hash(path))), path)
    if spec is None or spec.loader is None:
        return 98, b"<cannot load oracle>\n"
    mod = importlib.util.module_from_spec(spec)
    out = io.BytesIO()
    old_in, old_out, old_err, old_argv = sys.stdin, sys.stdout, sys.stderr, sys.argv
    # Both wrappers are kept by name: dropping the stdout wrapper to the garbage collector CLOSES the
    # BytesIO under it, and the caller then reads a closed buffer ("I/O operation on closed file") for
    # every area -- the first daemon run reported 99 for all 20 of them for exactly this.
    in_wrap = io.TextIOWrapper(io.BytesIO(payload), encoding="utf-8", errors="replace")
    out_wrap = io.TextIOWrapper(out, encoding="utf-8", errors="replace", write_through=True)
    rc = 0
    # Oracles install fake modules for their collaborator imports (`sys.modules["ruamel.yaml"] = stub`),
    # and in one process a stub outlives the oracle that made it: the next area imports the stub instead
    # of the real thing and dies (acp_gateway_server_flow was green alone, rc=99 after twenty others).
    # Restore what a request touched, but DISCARD only fabricated modules -- a module with no __spec__
    # and no __file__ is a stub, while a real import is the whole reason this daemon exists.
    mods_before = dict(sys.modules)
    # A module snapshot is NOT enough: an oracle that stubs its collaborator in place
    # (`hermes_cli.auth.authenticate = lambda ...`) mutates a module that was already imported, and that
    # patch survives a sys.modules restore -- the next area then runs against the stub (300-area batch:
    # api_server_flow went 0 -> 1, apid 0 -> 99). Snapshot every loaded module's attribute dict too.
    attrs_before = {}
    for _k, _v in mods_before.items():
        if _k == "sys":
            # sys is restored by hand below (stdin/stdout); builtins is NOT excluded: an oracle that
            # patches builtins.compile leaves every later oracle compiling against its stub, which is
            # exactly the STUBHUNT_FAIL("compile() arg 1 must be a string...") the 300-area run showed.
            continue
        try:
            attrs_before[_k] = dict(object.__getattribute__(_v, "__dict__"))
        except Exception:                 # noqa: BLE001
            continue
    path_before = list(sys.path)
    cwd_before = os.getcwd()
    env_before = dict(os.environ)
    try:
        sys.stdin = in_wrap
        sys.stdout = out_wrap
        sys.argv = [path]
        spec.loader.exec_module(mod)          # the __main__ guard does not fire on a named module
        main = getattr(mod, "main", None)
        if callable(main):
            rc = int(main() or 0)
    except SystemExit as exc:
        code = exc.code
        rc = code if isinstance(code, int) else (0 if code is None else 1)
    except BaseException:                     # noqa: BLE001 -- one bad oracle must not end the batch
        rc = 99
        out.write(traceback.format_exc().encode("utf-8", "replace"))
    finally:
        sys.stdin, sys.stdout, sys.stderr, sys.argv = old_in, old_out, old_err, old_argv
        # Undo the request's global state: replaced modules get their original back, fabricated ones go,
        # and path/cwd/env return to what the next oracle expects.
        for _k, _v in list(sys.modules.items()):
            if _k in mods_before:
                if mods_before[_k] is not _v:
                    sys.modules[_k] = mods_before[_k]
                continue
            # A lazy module stub can define __getattr__ requiring an argument, so plain getattr raises
            # TypeError here and the cleanup would kill every later request (200-area batch: 23 areas
            # went rc=99 from this one line). object.__getattribute__ skips the module's own __getattr__.
            # A fabricated module (types.ModuleType("hermes_cli.auth")) has NEITHER attribute, so an
            # AttributeError here means "stub", not "unjudgeable": keeping it made auth_url fail with
            # "cannot import name 'is_actual_local_base_url' from 'hermes_cli.auth' (unknown location)"
            # right after api_server_flow installed its hermes_cli stub.
            _is_stub = _mod_attr(_v, "__spec__") in (None, _MISSING) and _mod_attr(_v, "__file__") in (None, _MISSING)
            if _is_stub:
                del sys.modules[_k]
        # Undo in-place monkeypatches: drop attributes the request added to a pre-existing module and
        # put back the ones it replaced. Without this a stubbed collaborator outlives its oracle.
        for _k, _snap in attrs_before.items():
            _m = sys.modules.get(_k)
            if _m is None:
                continue
            try:
                _d = object.__getattribute__(_m, "__dict__")
            except Exception:             # noqa: BLE001
                continue
            try:
                for _a in [a for a in _d if a not in _snap]:
                    try:
                        del _d[_a]
                    except Exception:     # noqa: BLE001
                        pass
                for _a, _v0 in _snap.items():
                    if _d.get(_a, _MISSING) is not _v0:
                        try:
                            _d[_a] = _v0
                        except Exception:  # noqa: BLE001
                            pass
            except Exception:             # noqa: BLE001
                continue
        sys.path[:] = path_before
        with suppress(Exception):
            os.chdir(cwd_before)
        os.environ.clear()
        os.environ.update(env_before)
        for _w in (out_wrap, in_wrap):
            try:
                _w.flush()
            except Exception:                 # noqa: BLE001
                pass
            try:
                _w.detach()                   # keep the buffers readable after the wrapper dies
            except Exception:                 # noqa: BLE001
                pass
    return rc, out.getvalue()


def main() -> int:
    _install_guards()
    real_in = sys.stdin
    real_out = sys.stdout
    for line in real_in:
        line = line.strip()
        if not line:
            continue
        try:
            req = json.loads(line)
        except ValueError:
            continue
        try:
            rc, body = run_one(req["oracle"], base64.b64decode(req.get("in_b64") or ""))
        except Exception:                     # noqa: BLE001
            rc, body = 99, traceback.format_exc().encode("utf-8", "replace")
        reply = {"id": req.get("id"), "rc": rc, "out_b64": base64.b64encode(body).decode("ascii")}
        real_out.write(json.dumps(reply) + "\n")
        real_out.flush()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
