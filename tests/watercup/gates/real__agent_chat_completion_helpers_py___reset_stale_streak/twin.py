"""twin for agent/chat_completion_helpers.py:_reset_stale_streak."""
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
    PY_FN = "_reset_stale_streak"
    C_FN = "_reset_stale_streak"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(_consecutive_stale_streams=5)
        self._fn(agent)
        return str(agent._consecutive_stale_streams)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
