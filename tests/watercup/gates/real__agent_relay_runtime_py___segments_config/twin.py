"""twin for agent/relay_runtime.py:_segments_config."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_runtime.py"
    PY_FN = "_segments_config"
    C_FN = "_segments_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        lazy = mod._SEGMENTS_CONFIG
        saved = lazy._value
        try:
            lazy._value = dict(fx.get("config") or {})
            r = self._fn()
            return ",".join(sorted(str(k) for k in r.keys()))
        finally:
            lazy._value = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
