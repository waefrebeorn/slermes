"""twin for agent/proxy_sources/iron_proxy.py:_pidfile."""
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
    PY_FN = "_pidfile"
    C_FN = "_pidfile"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_dir = getattr(mod, "_proxy_state_dir", None)
        try:
            if saved_dir is not None:
                mod._proxy_state_dir = lambda: Path(tempfile.mkdtemp())
            return str(Path(self._fn()).name)
        finally:
            if saved_dir is not None:
                mod._proxy_state_dir = saved_dir

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
