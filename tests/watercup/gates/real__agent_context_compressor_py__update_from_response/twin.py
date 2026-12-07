"""twin for agent/context_compressor.py:update_from_response."""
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
    PY_FN = "update_from_response"
    C_FN = "update_from_response"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ContextCompressor)
        obj._threshold_tokens = 10000
        obj._ineffective_compression_count = 2
        obj._anti_thrash_recovery_deadline = None
        obj._structural_no_op_backoff_until = 0.0
        obj._verify_compaction_cleared_threshold = True
        obj.awaiting_real_usage_after_compression = True
        obj.update_from_response({"prompt_tokens": fx.get("prompt"), "completion_tokens": fx.get("completion")})
        return "%s|%s|%s" % (obj.last_total_tokens, obj._verify_compaction_cleared_threshold, obj.awaiting_real_usage_after_compression)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
