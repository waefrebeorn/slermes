"""twin for agent/conversation_loop.py:_provider_overflow_exhausted_result."""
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
    PY_FN = "_provider_overflow_exhausted_result"
    C_FN = "_provider_overflow_exhausted_result"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        calls = []
        agent = types.SimpleNamespace(_flush_status_buffer=lambda: calls.append(1), log_prefix="")
        try:
            r = self._fn(agent, fx.get("messages") or [], fx.get("conversation_history") or [], 1, int(fx.get("request_pressure_tokens") or 999999), 3)
            return "%s|%d" % (str(r.get("failure_reason")), len(calls)) if isinstance(r, dict) else str(r)[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
