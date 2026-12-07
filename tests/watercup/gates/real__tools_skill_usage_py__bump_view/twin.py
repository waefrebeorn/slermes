"""twin for tools/skill_usage.py:bump_view."""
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
    PY_FN = "bump_view"
    C_FN = "bump_view"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        saved_mut = getattr(mod, "_mutate", None)
        try:
            if saved_mut is not None:
                mod._mutate = lambda name, mutator, **kw: calls.append(name)
            self._fn(fx.get("skill_name") or "s1")
            return "called" if calls else "silent"
        finally:
            if saved_mut is not None:
                mod._mutate = saved_mut

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
