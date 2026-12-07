"""twin for agent/context_compressor.py:_emit_init_summary_once."""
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
    PY_FN = "_emit_init_summary_once"
    C_FN = "_emit_init_summary_once"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ContextCompressor)
        obj._log_init_summary = True
        obj.model = "m1"
        obj._resolved_context_length = 1000
        obj._threshold_tokens = 500
        obj.threshold_percent = 0.5
        obj.summary_target_ratio = 0.2
        obj._tail_token_budget = 100
        obj.provider = None
        obj.base_url = None
        obj._emit_init_summary_once()
        return str(obj._log_init_summary)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
