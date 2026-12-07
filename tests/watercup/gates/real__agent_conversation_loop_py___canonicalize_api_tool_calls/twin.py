"""twin for agent/conversation_loop.py:_canonicalize_api_tool_calls."""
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
    PY_FN = "_canonicalize_api_tool_calls"
    C_FN = "_canonicalize_api_tool_calls"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        msgs = fx.get("messages") or [{"role": "assistant", "tool_calls": [{"id": "c1", "function": {"name": "f", "arguments": "{\"b\": 1, \"a\": 2}"}}]}]
        self._fn(msgs)
        return str(msgs[0]["tool_calls"][0]["function"]["arguments"])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
