"""twin for agent/context_compressor.py:_is_synthetic_compression_user_turn."""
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
    PY_FN = "_is_synthetic_compression_user_turn"
    C_FN = "_is_synthetic_compression_user_turn"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = self._mod.ContextCompressor
        msg = {"role": fx.get("role"), "content": fx.get("content")}
        return str(cls._is_synthetic_compression_user_turn(msg))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
