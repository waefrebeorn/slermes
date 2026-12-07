"""twin for agent/proxy_sources/iron_proxy.py:_read_pid."""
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
    PY_FN = "_read_pid"
    C_FN = "_read_pid"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_ro = getattr(mod, "_proxy_state_dir_ro", None)
        try:
            if saved_ro is not None:
                mod._proxy_state_dir_ro = lambda: Path(tempfile.mkdtemp())
            r = self._fn()
            return "None" if r is None else str(r)
        finally:
            if saved_ro is not None:
                mod._proxy_state_dir_ro = saved_ro

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
