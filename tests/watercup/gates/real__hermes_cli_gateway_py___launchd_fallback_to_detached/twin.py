"""twin for hermes_cli/gateway_launchd.py:_launchd_fallback_to_detached."""
import contextlib
import io
import json
import os
import subprocess
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway_launchd.py"
    PY_FN = "_launchd_fallback_to_detached"
    C_FN = "_launchd_fallback_to_detached"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved_spawn = None
        saved_marker = None
        gw_mod = None
        try:
            import hermes_cli.gateway as _gw
            gw_mod = _gw
            saved_spawn = getattr(_gw, "_spawn_detached_gateway", None)
            saved_marker = getattr(_gw, "_write_launchd_unsupported_marker", None)
            if saved_spawn is not None:
                _gw._spawn_detached_gateway = lambda: True
            if saved_marker is not None:
                _gw._write_launchd_unsupported_marker = lambda: None
        except Exception:
            pass
        _buf = io.StringIO()
        try:
            with contextlib.redirect_stdout(_buf):
                r = self._fn(fx.get("reason") or "r", exit_on_failure=False)
            _out = _buf.getvalue().strip()
            return (_out.splitlines()[0] if _out else str(r))[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            if gw_mod is not None and saved_spawn is not None:
                gw_mod._spawn_detached_gateway = saved_spawn
            if gw_mod is not None and saved_marker is not None:
                gw_mod._write_launchd_unsupported_marker = saved_marker

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
