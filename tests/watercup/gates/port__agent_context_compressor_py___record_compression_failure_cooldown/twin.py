"""twin for agent/context_compressor.py:_record_compression_failure_cooldown."""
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
    PY_FN = "_record_compression_failure_cooldown"
    C_FN = "_record_compression_failure_cooldown"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ContextCompressor)
        import time as _time
        obj._summary_failure_cooldown_until = 0.0
        obj._last_summary_error = None
        obj._session_db = None
        obj._session_id = ""
        obj._record_compression_failure_cooldown(float(fx.get("seconds") or 10), fx.get("error"))
        armed = obj._summary_failure_cooldown_until > _time.monotonic()
        return "%s|%s" % ("armed" if armed else "unarmed", obj._last_summary_error)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
