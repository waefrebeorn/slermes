"""twin for agent/context_compressor.py:record_timeout_failure."""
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
    PY_FN = "record_timeout_failure"
    C_FN = "record_timeout_failure"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ContextCompressor)
        obj._consecutive_timeout_failures = 0
        obj._consecutive_truncation_failures = 0
        obj.tail_mode = "lean"
        calls = []
        obj._record_compression_failure_cooldown = lambda seconds, error: calls.append((seconds, error))
        obj.record_timeout_failure(fx.get("error") or "boom")
        return calls[0][1] if calls else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
