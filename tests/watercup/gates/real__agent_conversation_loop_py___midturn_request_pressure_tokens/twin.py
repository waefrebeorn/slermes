"""twin for agent/conversation_loop.py:_midturn_request_pressure_tokens."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_loop.py"
    PY_FN = "_midturn_request_pressure_tokens"
    C_FN = "_midturn_request_pressure_tokens"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace()
        try:
            r = self._fn(agent, fx.get("api_messages") or [], fx.get("effective_system") or "", int(fx.get("approx_tokens") or 100))
            return str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
