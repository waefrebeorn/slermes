"""twin for tools/skill_usage.py:mark_agent_created."""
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
    PY_FN = "mark_agent_created"
    C_FN = "mark_agent_created"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        saved_sf = getattr(mod, "_set_field", None)
        try:
            if saved_sf is not None:
                mod._set_field = lambda name, key, value: calls.append((name, key, value)) or True
            self._fn(fx.get("skill_name") or "s1")
            return "%s|%s" % (calls[0][1], calls[0][2]) if calls else "silent"
        finally:
            if saved_sf is not None:
                mod._set_field = saved_sf

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
