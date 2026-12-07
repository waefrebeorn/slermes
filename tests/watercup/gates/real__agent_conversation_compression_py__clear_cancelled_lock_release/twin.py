"""twin for agent/conversation_compression.py:clear_cancelled_lock_release."""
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
    PY_FN = "clear_cancelled_lock_release"
    C_FN = "clear_cancelled_lock_release"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        fence = mod.CompressionCommitFence()
        release = lambda: None
        fence._cancelled_lock_release = release
        fence.clear_cancelled_lock_release(release)
        return "None" if fence._cancelled_lock_release is None else "kept"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
