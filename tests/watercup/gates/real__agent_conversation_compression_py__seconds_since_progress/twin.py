"""twin for agent/conversation_compression.py:seconds_since_progress."""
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
    PY_FN = "seconds_since_progress"
    C_FN = "seconds_since_progress"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        fence = mod.CompressionCommitFence()
        import time as _time
        fence._last_progress = _time.monotonic() - float(fx.get("age") or 0)
        r = fence.seconds_since_progress()
        return "ge" if r >= 4.9 else "lt"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
