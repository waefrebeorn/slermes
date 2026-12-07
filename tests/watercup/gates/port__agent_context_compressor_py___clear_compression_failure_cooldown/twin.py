"""twin for agent/context_compressor.py:_clear_compression_failure_cooldown."""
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
    PY_FN = "_clear_compression_failure_cooldown"
    C_FN = "_clear_compression_failure_cooldown"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ContextCompressor)
        import time as _time
        cls = mod.ContextCompressor
        saved_dw = cls._durable_write
        writes = []
        try:
            cls._durable_write = lambda self_obj, *a, **kw: writes.append(a[0] if a else "") or True
            obj._compression_cancelled_check = (lambda: True) if fx.get("cancelled") else None
            obj._summary_failure_cooldown_until = _time.monotonic() + 60
            obj._last_summary_error = "err"
            obj._consecutive_timeout_failures = 2
            obj._consecutive_truncation_failures = 1
            obj._cooldown_persist_failed = True
            obj._clear_compression_failure_cooldown()
            return "kept" if obj._summary_failure_cooldown_until > _time.monotonic() else "cleared"
        finally:
            cls._durable_write = saved_dw

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
