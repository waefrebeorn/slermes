"""twin for hermes_cli/gateway_launchd.py:_append_launchd_reload_log."""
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
    PY_FN = "_append_launchd_reload_log"
    C_FN = "_append_launchd_reload_log"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _td = tempfile.mkdtemp()
        _target = Path(_td) / "launchd-reload.log"
        mod = self._mod
        saved = getattr(mod, "_launchd_reload_log_path", None)
        try:
            if saved is not None:
                mod._launchd_reload_log_path = lambda: _target
            r = self._fn(fx.get("message") or "m")
            return "returned" if r is None else "value"
        finally:
            if saved is not None:
                mod._launchd_reload_log_path = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
