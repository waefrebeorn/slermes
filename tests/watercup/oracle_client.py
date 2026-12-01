#!/usr/bin/env python3
"""oracle_client.py -- one oracle interpreter per RUN, not one per area.

The ledger and the baker both start a CPython per area just to recompute an answer, and the
interpreter start is the entire cost: importing the live reference (hermes_cli.auth pulls the
provider registry, model_metadata pulls the catalog) takes ~0.3-1.1 s while the answer takes
microseconds. Measured on this box over 200 areas: 0.353 s/area as a fresh process,
0.077 s/area through the daemon, identical verdicts.

The daemon (oracle_daemon.py) runs beside this file. `grade()` is the only entry point callers
need: it uses the daemon when the area needs no private environment, and a real subprocess when
it does (a sandboxed HOME cannot be applied to an already-running interpreter).
"""
from __future__ import annotations

import base64
import json
import os
import subprocess
from contextlib import suppress

HERE = os.path.dirname(os.path.abspath(__file__))
DAEMON = os.path.join(HERE, "oracle_daemon.py")

_LOCK = None
_DAEMON = None
# OFF by default, and that is a measurement result rather than caution: over 300 areas the daemon
# answered 3.6-9.5x faster but was not verdict-identical (10 areas that are green alone came back rc=99
# or rc=1 after their neighbours ran), even with module, attribute, builtin, path, cwd and env restore.
# An oracle that flips green->red silently is the one failure this pipeline cannot tolerate, so the
# per-area process stays the truth until equivalence is proven. Opt in with SLERMES_ORACLE_DAEMON=1.
_DISABLED = os.environ.get("SLERMES_ORACLE_DAEMON") != "1"


def _lock():
    global _LOCK
    if _LOCK is None:
        import threading
        _LOCK = threading.Lock()
    return _LOCK


class OracleDaemon:
    def __init__(self, python: str) -> None:
        self.proc = subprocess.Popen(
            [python, DAEMON], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
            stderr=subprocess.DEVNULL, text=True, encoding="utf-8", bufsize=1,
        )
        self.n = 0

    def run(self, oracle: str, payload: bytes) -> subprocess.CompletedProcess:
        self.n += 1
        req = {"id": self.n, "oracle": oracle, "in_b64": base64.b64encode(payload).decode("ascii")}
        assert self.proc.stdin and self.proc.stdout
        self.proc.stdin.write(json.dumps(req) + "\n")
        self.proc.stdin.flush()
        line = self.proc.stdout.readline()
        if not line:
            raise RuntimeError("oracle daemon closed its pipe")
        rep = json.loads(line)
        return subprocess.CompletedProcess([oracle], int(rep["rc"]), base64.b64decode(rep["out_b64"]), b"")

    def close(self) -> None:
        with suppress(Exception):
            if self.proc.stdin:
                self.proc.stdin.close()
        with suppress(Exception):
            self.proc.kill()


def grade(oracle: str, payload: bytes, *, python: str, env: dict | None,
          argv=(), timeout: int = 180, runner=None) -> subprocess.CompletedProcess:
    """Grade one area's harness output.

    *env* is the environment the oracle needs. A non-None env means the area wants its own
    sandbox, which a shared interpreter cannot have, so that case uses a real process; *runner*
    is the caller's bounded-process helper (the ledger kills the whole tree on timeout).
    """
    global _DAEMON
    _enc_env = dict(os.environ, PYTHONIOENCODING="utf-8", PYTHONUTF8="1")
    if _DISABLED or env is not None:
        if runner is not None:
            return runner(list(argv), payload, env if env is not None else _enc_env, timeout)
        return subprocess.run(list(argv), input=payload, capture_output=True, env=(env or _enc_env), timeout=timeout)
    with _lock():
        for _attempt in (0, 1):
            try:
                if _DAEMON is None:
                    _DAEMON = OracleDaemon(python)
                return _DAEMON.run(oracle, payload)
            except Exception:            # noqa: BLE001 -- a dead daemon must not lose the area
                if _DAEMON is not None:
                    _DAEMON.close()
                _DAEMON = None
    if runner is not None:
        return runner(list(argv), payload, _enc_env, timeout)
    return subprocess.run(list(argv), input=payload, capture_output=True, env=_enc_env, timeout=timeout)
