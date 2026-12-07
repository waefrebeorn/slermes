"""twin for agent/agent_runtime_helpers.py:sanitize_tool_call_arguments."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/agent_runtime_helpers.py"
    PY_FN = "sanitize_tool_call_arguments"
    C_FN = "sanitize_tool_call_arguments"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        msgs = fx.get("messages") or [{"role": "assistant", "content": "", "tool_calls": [{"id": "c1", "type": "function", "function": {"name": "f", "arguments": "{}"}}]}]
        return str(self._fn(msgs))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
