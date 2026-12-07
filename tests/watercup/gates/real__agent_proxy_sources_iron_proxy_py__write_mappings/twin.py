"""twin for agent/proxy_sources/iron_proxy.py:write_mappings."""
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
    PY_FN = "write_mappings"
    C_FN = "write_mappings"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        state = Path(tempfile.mkdtemp())
        saved_dir = getattr(mod, "_proxy_state_dir", None)
        saved_write = getattr(mod, "atomic_json_write", None)
        try:
            if saved_dir is not None:
                mod._proxy_state_dir = lambda: state
            if saved_write is not None:
                mod.atomic_json_write = lambda path, payload, mode=0o600: path.write_text("x")
            r = self._fn([])
            return str(Path(r).name)
        finally:
            if saved_dir is not None:
                mod._proxy_state_dir = saved_dir
            if saved_write is not None:
                mod.atomic_json_write = saved_write

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
