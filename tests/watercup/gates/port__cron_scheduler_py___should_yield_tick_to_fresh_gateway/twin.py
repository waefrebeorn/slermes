"""twin for cron/scheduler.py:_should_yield_tick_to_fresh_gateway."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cron/scheduler.py"
    PY_FN = "_should_yield_tick_to_fresh_gateway"
    C_FN = "_should_yield_tick_to_fresh_gateway"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_detect_gateway_code_skew", None)
        try:
            if saved is not None:
                mod._detect_gateway_code_skew = lambda: None
            r = self._fn()
            return "None" if r is None else "yield"
        finally:
            if saved is not None:
                mod._detect_gateway_code_skew = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
