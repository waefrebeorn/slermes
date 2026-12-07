"""twin for agent/chat_completion_helpers.py:_context_thread_target."""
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
    PY_FN = "_context_thread_target"
    C_FN = "_context_thread_target"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        calls = []
        wrapped = self._fn(lambda: calls.append(1))
        wrapped()
        return "ran" if calls else "silent"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
