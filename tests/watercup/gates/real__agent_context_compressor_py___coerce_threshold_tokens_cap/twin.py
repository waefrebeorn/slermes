"""twin for agent/context_compressor.py:_coerce_threshold_tokens_cap."""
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
    PY_FN = "_coerce_threshold_tokens_cap"
    C_FN = "gw_ctx_coerce_max_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        R = object.__new__(mod.ContextCompressor)
        r = R._coerce_threshold_tokens_cap(fx.get("value"))
        return str(r) if r is not None else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
