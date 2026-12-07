"""twin for agent/conversation_compression.py:cancel_before_commit."""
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
    PY_FN = "cancel_before_commit"
    C_FN = "cancel_before_commit"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        fence = mod.CompressionCommitFence()
        r = fence.cancel_before_commit()
        return "%s|%s" % (r, fence.is_cancelled)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
