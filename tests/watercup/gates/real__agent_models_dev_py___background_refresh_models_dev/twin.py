"""twin for agent/models_dev.py:_background_refresh_models_dev."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/models_dev.py"
    PY_FN = "_background_refresh_models_dev"
    C_FN = "_background_refresh_models_dev"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        saved_refresh = getattr(mod, "_refresh_locked", None)
        saved_flag = getattr(mod, "_models_dev_refresh_in_flight", None)
        try:
            if saved_refresh is not None:
                mod._refresh_locked = lambda where: calls.append(where)
            r = self._fn()
            return "called" if calls else "silent"
        finally:
            if saved_refresh is not None:
                mod._refresh_locked = saved_refresh
            if hasattr(mod, "_models_dev_refresh_in_flight"):
                mod._models_dev_refresh_in_flight = saved_flag

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
