"""twin for agent/chat_completion_helpers.py:_touch_stale_kill_activity."""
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
    PY_FN = "_touch_stale_kill_activity"
    C_FN = "_touch_stale_kill_activity"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        calls = []
        agent = types.SimpleNamespace(_touch_activity=lambda msg: calls.append(msg))
        self._fn(agent, float(fx.get("elapsed") or 65.9))
        return "touched:%s" % calls[0] if calls else "silent"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
