"""twin for agent/context_compressor.py:should_compress_info."""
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
    PY_FN = "should_compress_info"
    C_FN = "should_compress_info"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ContextCompressor)
        obj.last_prompt_tokens = fx.get("tokens")
        obj._threshold_tokens = fx.get("threshold")
        obj._automatic_compression_blocked = lambda: bool(fx.get("blocked"))
        obj._compression_block_reason = lambda: "ineffective"
        r = obj.should_compress_info(fx.get("tokens"))
        return "%s|%s" % (r[0], r[1])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
