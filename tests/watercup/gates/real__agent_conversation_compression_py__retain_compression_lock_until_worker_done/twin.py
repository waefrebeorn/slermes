"""twin for agent/conversation_compression.py:retain_compression_lock_until_worker_done."""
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
    PY_FN = "retain_compression_lock_until_worker_done"
    C_FN = "retain_compression_lock_until_worker_done"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        fence = mod.CompressionCommitFence()
        fence.retain_compression_lock_until_worker_done()
        return str(fence._retain_cancelled_lock_until_worker_done)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
