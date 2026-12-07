"""twin for agent/relay_runtime.py:current_profile_key."""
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
    PY_FN = "current_profile_key"
    C_FN = "current_profile_key"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_home = getattr(mod, "get_hermes_home", None)
        try:
            if saved_home is not None:
                mod.get_hermes_home = lambda: Path(fx.get("home") or "/home/u/.hermes")
            return str(self._fn()).replace("\\", "/")
        finally:
            if saved_home is not None:
                mod.get_hermes_home = saved_home

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
