"""twin for hermes_cli/gateway.py:_reaper_candidate_is_supervisor_owned."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_reaper_candidate_is_supervisor_owned"
    C_FN = "_reaper_candidate_is_supervisor_owned"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod.is_windows
        try:
            mod.is_windows = lambda: bool(fx.get("is_windows"))
            return "1" if self._fn(int(fx.get("pid") or 0)) else "0"
        finally:
            mod.is_windows = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
