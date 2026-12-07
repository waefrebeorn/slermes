"""twin for cron/lifecycle_guard.py:_named_profile_is_current."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cron/lifecycle_guard.py"
    PY_FN = "_named_profile_is_current"
    C_FN = "_named_profile_is_current"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_current_profile_name", None)
        try:
            if saved is not None:
                mod._current_profile_name = lambda: "work"
            return str(self._fn(fx.get("named") or "WORK"))
        finally:
            if saved is not None:
                mod._current_profile_name = saved


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
