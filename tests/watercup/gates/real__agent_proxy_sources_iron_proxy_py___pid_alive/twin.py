"""twin for agent/proxy_sources/iron_proxy.py:_pid_alive."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/proxy_sources/iron_proxy.py"
    PY_FN = "_pid_alive"
    C_FN = "_pid_alive"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(int(fx.get("pid") or 0)))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
