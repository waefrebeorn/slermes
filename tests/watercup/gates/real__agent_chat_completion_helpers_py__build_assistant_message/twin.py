"""twin for agent/chat_completion_helpers.py:build_assistant_message."""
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
    PY_FN = "build_assistant_message"
    C_FN = "build_assistant_message"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace()
        msg_in = types.SimpleNamespace(content=fx.get("content") or "hi", tool_calls=None, reasoning_content=None)
        try:
            r = self._fn(agent, msg_in, fx.get("finish_reason") or "stop")
            return "%s|%s|%s" % (r.get("role"), r.get("content"), r.get("finish_reason")) if isinstance(r, dict) else str(type(r).__name__)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
