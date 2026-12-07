"""twin for hermes_cli/gateway_windows.py:_collect_gateway_stop_pids."""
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
    PY_FN = "_collect_gateway_stop_pids"
    C_FN = "_collect_gateway_stop_pids"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_gateway_pids", None)
        try:
            if saved is not None:
                mod._gateway_pids = lambda: list(fx.get("pids") or [])
            return ",".join(str(x) for x in self._fn(fx.get("primary_pid")))
        finally:
            if saved is not None:
                mod._gateway_pids = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
