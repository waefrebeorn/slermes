"""twin for hermes_cli/gateway.py:_launchd_print_service_pid."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_launchd_print_service_pid"
    C_FN = "_launchd_print_service_pid"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import subprocess as _sp
        saved_run = _sp.run
        try:
            if fx.get("raise_fnf"):
                def _raise(*a, **kw):
                    raise FileNotFoundError("launchctl")
                _sp.run = _raise
            else:
                _sp.run = lambda *a, **kw: types.SimpleNamespace(returncode=int(fx.get("returncode") or 0), stdout=fx.get("stdout") or "")
            r = self._fn(fx.get("domain") or "gui/501", fx.get("label") or "ai.hermes.gateway")
            return "%s|%s" % (r[0], r[1] if r[1] else "none")
        finally:
            _sp.run = saved_run

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
