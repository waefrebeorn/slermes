"""twin for agent/context_compressor.py:on_session_start."""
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
    PY_FN = "on_session_start"
    C_FN = "on_session_start"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ContextCompressor)
        obj._fallback_compression_streak = 2
        obj._ineffective_compression_count = 1
        obj._consecutive_overload_aborts = 3
        obj._fallback_probe_at = 9.5
        obj._session_id = "old"
        obj._session_db = None
        obj._persistence = None
        obj._summary_failure_cooldown_until = 0.0
        obj._last_summary_error = None
        obj._previous_summary = "prev"
        obj._consecutive_timeout_failures = 0
        obj._consecutive_truncation_failures = 0
        obj._cooldown_persist_failed = False
        obj._last_compress_aborted = True
        obj._structural_no_op_backoff_until = 0.0
        obj._micro_compact_passes = 5
        obj._micro_compact_tokens_saved_total = 7
        obj._micro_compact_turns_since_pass = 3
        obj.quiet_mode = True
        obj.on_session_start(fx.get("new_id") or "new1", boundary_reason="compression", old_session_id="old")
        return "%s|%s" % (obj._session_id, obj._fallback_compression_streak)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
