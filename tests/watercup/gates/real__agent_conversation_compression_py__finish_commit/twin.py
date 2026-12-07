"""twin for agent/conversation_compression.py:finish_commit."""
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
    PY_FN = "finish_commit"
    C_FN = "finish_commit"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        fence = mod.CompressionCommitFence()
        fence.begin_commit()
        fence.finish_commit()
        return str(fence.commit_in_flight)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
