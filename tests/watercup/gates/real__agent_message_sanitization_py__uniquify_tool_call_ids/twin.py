"""twin for agent/message_sanitization.py:uniquify_tool_call_ids."""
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
    PY_FN = "uniquify_tool_call_ids"
    C_FN = "uniquify_tool_call_ids"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        tcs = fx.get("tool_calls") or []
        r = self._fn(tcs)
        return ",".join(str(t.get("id")) for t in r)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
