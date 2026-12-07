"""twin for gateway/status.py:looks_like_gateway_runtime_command_line."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/status.py"
    PY_FN = "looks_like_gateway_runtime_command_line"
    C_FN = "looks_like_gateway_runtime_command_line"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return "1" if self._fn(fx.get("command")) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
