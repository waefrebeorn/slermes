"""twin for gateway/status.py:is_gateway_runtime_lock_active."""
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
    PY_FN = "is_gateway_runtime_lock_active"
    C_FN = "is_gateway_runtime_lock_active"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._is_gateway_runtime_lock_active_strict
        try:
            mod._is_gateway_runtime_lock_active_strict = lambda p: bool(fx.get("strict_result"))
            arg = Path("/x/gateway.lock") if fx.get("path_given") else None
            r = self._fn(arg) if fx.get("path_given") else self._fn()
            return "1" if r else "0"
        finally:
            mod._is_gateway_runtime_lock_active_strict = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
