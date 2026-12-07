"""twin for tools/skill_usage.py:is_bundled."""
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
    PY_FN = "is_bundled"
    C_FN = "is_bundled"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_names = getattr(mod, "_read_bundled_names", None)
        try:
            if saved_names is not None:
                mod._read_bundled_names = lambda: {fx.get("skill_name") or "s1"}
            return str(self._fn(fx.get("skill_name") or "s1"))
        finally:
            if saved_names is not None:
                mod._read_bundled_names = saved_names

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
