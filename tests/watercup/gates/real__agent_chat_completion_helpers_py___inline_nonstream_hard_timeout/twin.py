"""twin for agent/chat_completion_helpers.py:_inline_nonstream_hard_timeout."""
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
    PY_FN = "_inline_nonstream_hard_timeout"
    C_FN = "_inline_nonstream_hard_timeout"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(float(fx.get("stale_timeout") or 0))
        return "None" if r is None else type(r).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
