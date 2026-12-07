"""twin for agent/conversation_compression.py:_replace_message_content."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_compression.py"
    PY_FN = "_replace_message_content"
    C_FN = "_replace_message_content"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        msg = dict(fx.get("message") or {})
        self._fn(msg, fx.get("content"))
        return ",".join(sorted(msg.keys()))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
