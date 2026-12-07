"""twin for agent/context_compressor.py:_automatic_compression_blocked_locally."""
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
    PY_FN = "_automatic_compression_blocked_locally"
    C_FN = "_automatic_compression_blocked_locally"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ContextCompressor)
        import time as _time
        now = _time.monotonic()
        obj._summary_failure_cooldown_until = now + 60 if fx.get("cooldown_active") else 0.0
        obj._structural_no_op_backoff_until = 0.0
        obj.quiet_mode = True
        obj._ineffective_compression_count = 0
        obj._anti_thrash_recovery_deadline = None
        return str(obj._automatic_compression_blocked_locally())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
