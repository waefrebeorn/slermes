"""twin for agent/chat_completion_helpers.py:interruptible_streaming_api_call."""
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
    PY_FN = "interruptible_streaming_api_call"
    C_FN = "interruptible_streaming_api_call"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(_interrupt_requested=True)
        try:
            self._fn(agent, {"model": "m1"})
            return "returned"
        except InterruptedError:
            return "raised"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
