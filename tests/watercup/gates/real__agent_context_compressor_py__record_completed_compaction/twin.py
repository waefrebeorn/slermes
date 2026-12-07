"""twin for agent/context_compressor.py:record_completed_compaction."""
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
    PY_FN = "record_completed_compaction"
    C_FN = "record_completed_compaction"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ContextCompressor)
        obj._structural_no_op_backoff_until = 99.0
        obj._fallback_compression_streak = 3
        obj.quiet_mode = True
        obj.record_completed_compaction(feasibility_skip=bool(fx.get("feasibility_skip")))
        return "%s|%s|%s" % (obj._structural_no_op_backoff_until, obj._verify_compaction_cleared_threshold, obj._fallback_compression_streak)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
