"""twin for tools/skill_usage.py:record_created."""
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
    PY_FN = "record_created"
    C_FN = "record_created"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        saved_me = getattr(mod, "_mutate_and_emit", None)
        try:
            if saved_me is not None:
                mod._mutate_and_emit = lambda name, action, mut, **kw: calls.append(action)
            self._fn(fx.get("skill_name") or "s1", agent_created=bool(fx.get("agent_created", True)))
            return str(calls[0]) if calls else "silent"
        finally:
            if saved_me is not None:
                mod._mutate_and_emit = saved_me

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
