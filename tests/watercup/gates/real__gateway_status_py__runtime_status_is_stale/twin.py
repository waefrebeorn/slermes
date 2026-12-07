"""twin for gateway/status.py:runtime_status_is_stale."""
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
    PY_FN = "runtime_status_is_stale"
    C_FN = "runtime_status_is_stale"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._marker_is_stale
        try:
            mod._marker_is_stale = lambda value, ttl: not bool(fx.get("marker_fresh"))
            r = self._fn(fx.get("record"))
            return "1" if r else "0"
        finally:
            mod._marker_is_stale = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
