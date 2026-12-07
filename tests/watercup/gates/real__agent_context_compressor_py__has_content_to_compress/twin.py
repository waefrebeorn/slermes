"""twin for agent/context_compressor.py:has_content_to_compress."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "has_content_to_compress"
    C_FN = "has_content_to_compress"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ContextCompressor)
        obj._protect_head_size = lambda messages: int(fx.get("start") or 0)
        obj._align_boundary_forward = lambda messages, n: int(fx.get("start") or 0)
        obj._find_tail_cut_by_tokens = lambda messages, start: int(fx.get("end") or 0)
        msgs = [dict(m) for m in (fx.get("messages") or [])]
        return str(obj.has_content_to_compress(msgs))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
