"""twin for agent/conversation_compression.py:finish_lock_setup."""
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
    PY_FN = "finish_lock_setup"
    C_FN = "finish_lock_setup"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        fence = mod.CompressionCommitFence()
        fence.begin_lock_setup()
        fence.finish_lock_setup()
        got = fence._lock.acquire(blocking=False)
        if got:
            fence._lock.release()
        return str(got)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
