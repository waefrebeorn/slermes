"""twin for agent/moa_loop.py:_redact_trace_messages."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/moa_loop.py"
    PY_FN = "_redact_trace_messages"
    C_FN = "_redact_trace_messages"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("messages") or [])
        return "count:%d" % len(r) if isinstance(r, list) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
