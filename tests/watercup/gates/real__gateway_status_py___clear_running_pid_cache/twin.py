"""twin for gateway/status.py:_clear_running_pid_cache."""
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
    PY_FN = "_clear_running_pid_cache"
    C_FN = "_clear_running_pid_cache"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        mod._gateway_running_pid_cache.clear()
        before = 0
        mod._gateway_running_pid_cache[("x", True, True)] = (0.0, (True, 1, 1), 4242)
        self._fn()
        return "%d|%d" % (before + 1, len(mod._gateway_running_pid_cache))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
