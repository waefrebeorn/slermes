"""twin for agent/conversation_compression.py:try_cancel_before_commit."""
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
    PY_FN = "try_cancel_before_commit"
    C_FN = "try_cancel_before_commit"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        fence = mod.CompressionCommitFence()
        if fx.get("begin"):
            fence.begin_commit()
            r = fence.try_cancel_before_commit()
            fence.finish_commit()
            return "None" if r is None else str(r)
        return str(fence.try_cancel_before_commit())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
