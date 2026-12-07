"""twin for agent/chat_completion_helpers.py:_report_stale_nonstream_kill."""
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
    PY_FN = "_report_stale_nonstream_kill"
    C_FN = "_report_stale_nonstream_kill"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        calls = []
        agent = types.SimpleNamespace(_buffer_diagnostic_status=lambda msg: calls.append(msg))
        self._fn(agent, fx.get("api_kwargs") or {"model": "m1", "messages": [{"role": "user", "content": "hi"}]}, float(fx.get("elapsed") or 65), float(fx.get("stale_timeout") or 60))
        return "reported" if calls and "65s" in calls[0] else "other"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
