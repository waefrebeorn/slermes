"""twin for agent/context_compressor.py:_effective_threshold_percent."""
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
    PY_FN = "_effective_threshold_percent"
    C_FN = "gw_ctx_effective_pct_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        R = object.__new__(mod.ContextCompressor)
        return "%g" % R._effective_threshold_percent(int(fx.get("context_length") or 0), float(fx.get("threshold_percent") or 0))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
