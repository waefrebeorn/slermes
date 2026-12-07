"""twin for agent/conversation_compression.py:mark_commit_watermark_fenced."""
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
    PY_FN = "mark_commit_watermark_fenced"
    C_FN = "mark_commit_watermark_fenced"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        fence = mod.CompressionCommitFence()
        fence.mark_commit_watermark_fenced()
        return str(fence.commit_watermark_fenced)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
