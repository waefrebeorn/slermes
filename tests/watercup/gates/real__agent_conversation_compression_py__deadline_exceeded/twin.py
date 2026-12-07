"""twin for agent/conversation_compression.py:deadline_exceeded."""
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
    PY_FN = "deadline_exceeded"
    C_FN = "deadline_exceeded"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        fence = mod.CompressionCommitFence()
        import time as _time
        fence._deadline = (_time.monotonic() - 10.0) if fx.get("past") else None
        return str(fence.deadline_exceeded)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
