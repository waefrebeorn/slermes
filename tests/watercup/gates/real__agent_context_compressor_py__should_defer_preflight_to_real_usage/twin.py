"""twin for agent/context_compressor.py:should_defer_preflight_to_real_usage."""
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
    PY_FN = "should_defer_preflight_to_real_usage"
    C_FN = "should_defer_preflight_to_real_usage"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ContextCompressor)
        obj._threshold_tokens = fx.get("threshold")
        obj.awaiting_real_usage_after_compression = bool(fx.get("awaiting"))
        obj.last_prompt_tokens = fx.get("last")
        return str(obj.should_defer_preflight_to_real_usage(int(fx.get("rough") or 0)))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
