"""twin for gateway/status.py:_get_process_hermes_home."""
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
    PY_FN = "_get_process_hermes_home"
    C_FN = "_get_process_hermes_home"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod.get_process_hermes_home
        try:
            mod.get_process_hermes_home = lambda: Path(fx.get("home") or "/home/u/.hermes")
            return str(self._fn()).replace("\\", "/")
        finally:
            mod.get_process_hermes_home = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
