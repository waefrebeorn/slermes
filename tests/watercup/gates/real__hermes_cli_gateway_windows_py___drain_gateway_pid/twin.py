"""twin for hermes_cli/gateway_windows.py:_drain_gateway_pid."""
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
    PY_FN = "_drain_gateway_pid"
    C_FN = "_drain_gateway_pid"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(int(fx.get("pid") or 0), 1.0))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
