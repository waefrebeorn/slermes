"""twin for agent/context_compressor.py:_generate_summary."""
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
    PY_FN = "_generate_summary"
    C_FN = "_generate_summary"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ContextCompressor)
        import time as _time
        obj._compression_cancelled_check = None
        obj._summary_failure_cooldown_until = _time.monotonic() + 60
        obj._previous_summary = ""
        r = obj._generate_summary([{"role": "user", "content": "x"}])
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
