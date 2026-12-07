"""twin for gateway/status.py:recorded_gateway_home_conflicts."""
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
    PY_FN = "recorded_gateway_home_conflicts"
    C_FN = "recorded_gateway_home_conflicts"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._get_process_hermes_home
        try:
            mod._get_process_hermes_home = lambda: Path(fx.get("process_home") or "/home/u/.hermes")
            kw = {}
            if fx.get("expected_home") is not None:
                kw["expected_home"] = fx.get("expected_home")
            return "1" if self._fn(fx.get("record"), **kw) else "0"
        finally:
            mod._get_process_hermes_home = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
