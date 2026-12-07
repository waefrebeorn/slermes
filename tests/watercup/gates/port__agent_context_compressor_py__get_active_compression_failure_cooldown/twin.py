"""twin for agent/context_compressor.py:get_active_compression_failure_cooldown."""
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
    PY_FN = "get_active_compression_failure_cooldown"
    C_FN = "get_active_compression_failure_cooldown"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ContextCompressor)
        import time as _time
        obj._summary_failure_cooldown_until = _time.monotonic() + 30
        obj._last_summary_error = fx.get("error")
        r = obj.get_active_compression_failure_cooldown()
        if r is None:
            return "None"
        return "%s|%s" % ("active" if r.get("remaining_seconds", 0) > 0 else "stale", r.get("error"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
