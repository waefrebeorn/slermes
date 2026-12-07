"""twin for tools/skill_usage.py:_find_skill_dir."""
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
    PY_FN = "_find_skill_dir"
    C_FN = "_find_skill_dir"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp()) / "missing"
        saved_sd = getattr(mod, "_skills_dir", None)
        try:
            if saved_sd is not None:
                mod._skills_dir = lambda: td
            r = self._fn(fx.get("skill_name") or "nope")
            return "None" if r is None else str(r)
        finally:
            if saved_sd is not None:
                mod._skills_dir = saved_sd

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
