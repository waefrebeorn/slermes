"""twin for agent/proxy_sources/iron_proxy.py:load_mappings."""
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
    PY_FN = "load_mappings"
    C_FN = "load_mappings"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_dir = getattr(mod, "_proxy_state_dir", None)
        try:
            if saved_dir is not None:
                mod._proxy_state_dir = lambda: Path(tempfile.mkdtemp())
            r = self._fn()
            return "count:%d" % len(r) if isinstance(r, list) else str(r)
        finally:
            if saved_dir is not None:
                mod._proxy_state_dir = saved_dir

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
