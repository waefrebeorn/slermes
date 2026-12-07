"""twin for tools/skill_usage.py:is_curator_managed."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/skill_usage.py"
    PY_FN = "is_curator_managed"
    C_FN = "is_curator_managed"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_load = getattr(mod, "load_usage", None)
        try:
            if saved_load is not None:
                mod.load_usage = lambda: fx.get("usage") or {"s1": {"created_by": "agent"}}
            return str(self._fn(fx.get("skill_name") or "s1"))
        finally:
            if saved_load is not None:
                mod.load_usage = saved_load

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
