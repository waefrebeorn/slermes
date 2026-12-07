"""twin for agent/proxy_sources/iron_proxy.py:_proxy_state_dir_ro."""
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
    PY_FN = "_proxy_state_dir_ro"
    C_FN = "_proxy_state_dir_ro"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_constants")
        stub.get_hermes_home = lambda: Path(tempfile.mkdtemp())
        saved = sys.modules.get("hermes_constants")
        try:
            sys.modules["hermes_constants"] = stub
            r = self._fn()
            return str(Path(r).name) if r else "None"
        finally:
            if saved is None:
                sys.modules.pop("hermes_constants", None)
            else:
                sys.modules["hermes_constants"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
