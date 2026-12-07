"""twin for agent/conversation_compression.py:release_cancelled_compression_lock."""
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
    PY_FN = "release_cancelled_compression_lock"
    C_FN = "release_cancelled_compression_lock"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        fence = mod.CompressionCommitFence()
        calls = []
        fence._cancelled_lock_release = lambda: calls.append(1)
        fence.release_cancelled_compression_lock()
        return str(len(calls))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
