"""twin for agent/anthropic_message_convert.py:_convert_assistant_message."""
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
    PY_MODULE = "agent/anthropic_message_convert.py"
    PY_FN = "_convert_assistant_message"
    C_FN = "_convert_assistant_message"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn(fx.get("msg") or {"role": "assistant", "content": "hi"})
            return json.dumps(r, sort_keys=True)[:60] if isinstance(r, dict) else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
