"""twin for agent/relay_runtime.py:resolve_execution_context."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_runtime.py"
    PY_FN = "resolve_execution_context"
    C_FN = "resolve_execution_context"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        token = mod._MANAGED_CALLBACK_DEPTH.set(1)
        try:
            r = self._fn(fx.get("session_id") or "s1")
            return "%s|%s|%s" % (r[0], r[1], r[2])
        finally:
            mod._MANAGED_CALLBACK_DEPTH.reset(token)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
