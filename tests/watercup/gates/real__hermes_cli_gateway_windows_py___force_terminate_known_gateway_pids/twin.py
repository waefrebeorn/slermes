"""twin for hermes_cli/gateway_windows.py:_force_terminate_known_gateway_pids."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway_windows.py"
    PY_FN = "_force_terminate_known_gateway_pids"
    C_FN = "_force_terminate_known_gateway_pids"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_collect_gateway_stop_pids", None)
        try:
            if saved is not None:
                mod._collect_gateway_stop_pids = lambda primary=None: []
            r = self._fn({})
            return str(r)
        finally:
            if saved is not None:
                mod._collect_gateway_stop_pids = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
