"""twin for agent/chat_completion_helpers.py:estimate_request_context_tokens."""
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
    PY_FN = "estimate_request_context_tokens"
    C_FN = "estimate_request_context_tokens"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        payload = fx.get("payload") or {"messages": [{"role": "user", "content": "hello"}]}
        return str(self._fn(payload))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
