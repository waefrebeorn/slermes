"""twin for tools/skill_usage.py:get_record."""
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
    PY_FN = "get_record"
    C_FN = "get_record"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_load = getattr(mod, "load_usage", None)
        try:
            if saved_load is not None:
                mod.load_usage = lambda: fx.get("usage") or {"s1": {"created_by": "agent"}}
            r = self._fn(fx.get("skill_name") or "s1")
            return str(r.get("created_by")) if isinstance(r, dict) else str(r)
        finally:
            if saved_load is not None:
                mod.load_usage = saved_load

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
