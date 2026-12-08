"""twin for agent/message_sanitization.py:close_interrupted_tool_sequence."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/message_sanitization.py"
    PY_FN = "close_interrupted_tool_sequence"
    C_FN = "close_interrupted_tool_sequence"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        msgs = [{"role": "tool", "content": "r"}]
        r = self._fn(msgs, "done")
        return "%s:%d:%s:%s" % (r, len(msgs), msgs[-1].get("role"), msgs[-1].get("content"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
