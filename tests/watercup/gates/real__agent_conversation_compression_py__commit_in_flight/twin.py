"""twin for agent/conversation_compression.py:commit_in_flight."""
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
    PY_FN = "commit_in_flight"
    C_FN = "commit_in_flight"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        fence = mod.CompressionCommitFence()
        if fx.get("begin"):
            fence.begin_commit()
            r = fence.commit_in_flight
            fence.finish_commit()
            return str(r)
        return str(fence.commit_in_flight)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
