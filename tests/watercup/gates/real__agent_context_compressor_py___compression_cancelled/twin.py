"""twin for agent/context_compressor.py:_compression_cancelled."""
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
    PY_FN = "_compression_cancelled"
    C_FN = "_compression_cancelled"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ContextCompressor)
        if fx.get("has_check"):
            obj._compression_cancelled_check = lambda: bool(fx.get("cancelled"))
        else:
            obj._compression_cancelled_check = None
        return str(obj._compression_cancelled())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
