"""twin for agent/chat_completion_helpers.py:direct_api_call."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/chat_completion_helpers.py"
    PY_FN = "direct_api_call"
    C_FN = "direct_api_call"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        calls = []
        agent = types.SimpleNamespace(_consecutive_stale_streams=0, _touch_activity=lambda msg: calls.append(msg))
        try:
            self._fn(agent, {"model": "m1"})
            return "ok|%d" % len(calls)
        except Exception as exc:
            return "exc:%s|%d" % (type(exc).__name__, len(calls))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
