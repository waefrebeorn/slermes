"""twin for gateway/status.py:_looks_like_gateway_process."""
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
    PY_FN = "_looks_like_gateway_process"
    C_FN = "_looks_like_gateway_process"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._read_process_cmdline
        try:
            mod._read_process_cmdline = lambda pid: fx.get("cmdline")
            return "1" if self._fn(int(fx.get("pid") or 4242)) else "0"
        finally:
            mod._read_process_cmdline = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
