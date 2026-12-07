"""twin for agent/context_compressor.py:_compute_threshold_tokens."""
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
    PY_FN = "_compute_threshold_tokens"
    C_FN = "gw_ctx_threshold_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        R = object.__new__(mod.ContextCompressor)
        r = R._compute_threshold_tokens(int(fx.get("context_length") or 0), float(fx.get("threshold_percent") or 0), fx.get("max_tokens") if fx.get("has_max") else None)
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
