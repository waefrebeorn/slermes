"""twin for hermes_cli/gateway.py:_running_under_gateway_supervisor."""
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
    PY_FN = "_running_under_gateway_supervisor"
    C_FN = "_running_under_gateway_supervisor"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod.is_gateway_supervisor_process
        try:
            mod.is_gateway_supervisor_process = lambda: bool(fx.get("supervising"))
            return str(self._fn())
        finally:
            mod.is_gateway_supervisor_process = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
