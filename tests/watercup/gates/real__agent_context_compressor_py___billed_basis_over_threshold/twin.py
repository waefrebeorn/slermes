"""twin for agent/context_compressor.py:_billed_basis_over_threshold."""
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
    PY_FN = "_billed_basis_over_threshold"
    C_FN = "_billed_basis_over_threshold"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ContextCompressor)
        obj.threshold_tokens = fx.get("threshold")
        return str(obj._billed_basis_over_threshold(fx.get("current")))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
