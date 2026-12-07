"""twin for agent/chat_completion_helpers.py:should_use_direct_api_call."""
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
    PY_FN = "should_use_direct_api_call"
    C_FN = "should_use_direct_api_call"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(api_mode=fx.get("api_mode") or "chat_completions")
        return str(self._fn(agent))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
