"""twin for agent/context_compressor.py:should_compress."""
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
    PY_FN = "should_compress"
    C_FN = "should_compress"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ContextCompressor)
        obj.last_prompt_tokens = fx.get("tokens")
        obj._threshold_tokens = fx.get("threshold")
        obj._automatic_compression_blocked = lambda: bool(fx.get("blocked"))
        obj._compression_block_reason = lambda: "ineffective"
        return str(obj.should_compress())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
