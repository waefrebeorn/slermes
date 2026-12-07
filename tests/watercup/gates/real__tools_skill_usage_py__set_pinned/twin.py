"""twin for tools/skill_usage.py:set_pinned."""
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
    PY_FN = "set_pinned"
    C_FN = "set_pinned"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        saved_sf = getattr(mod, "_set_field", None)
        try:
            if saved_sf is not None:
                mod._set_field = lambda name, key, value: calls.append((name, key, value)) or True
            r = self._fn(fx.get("skill_name") or "s1", bool(fx.get("pinned", True)))
            return "%s|%s" % (r, calls[0][2] if calls else "none")
        finally:
            if saved_sf is not None:
                mod._set_field = saved_sf

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
