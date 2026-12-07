"""twin for agent/relay_runtime.py:apply_tool_request_intercepts."""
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
    PY_FN = "apply_tool_request_intercepts"
    C_FN = "apply_tool_request_intercepts"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "get_runtime", None)
        try:
            if saved is not None:
                mod.get_runtime = lambda create=True: None
            r = self._fn(session_id="sess", tool_name="mytool", args=dict(fx.get("args") or {}))
            return ",".join(sorted(str(k) for k in r.keys()))
        finally:
            if saved is not None:
                mod.get_runtime = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
