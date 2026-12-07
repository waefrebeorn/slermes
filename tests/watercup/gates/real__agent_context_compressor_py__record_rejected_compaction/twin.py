"""twin for agent/context_compressor.py:record_rejected_compaction."""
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
    PY_FN = "record_rejected_compaction"
    C_FN = "record_rejected_compaction"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ContextCompressor)
        obj._ineffective_compression_count = int(fx.get("before") or 1)
        obj.quiet_mode = True
        obj._structural_no_op_backoff_until = 0.0
        obj._anti_thrash_recovery_deadline = None
        obj.record_rejected_compaction()
        return str(obj._ineffective_compression_count)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
