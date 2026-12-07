"""twin for agent/context_compressor.py:update_model."""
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
    PY_FN = "update_model"
    C_FN = "update_model"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ContextCompressor)
        obj.model = "old"
        obj.provider = "p1"
        obj.base_url = ""
        obj.api_mode = "chat"
        obj._resolved_context_length = 111
        obj._threshold_tokens = 5
        obj._tail_token_budget = 5
        obj._max_summary_tokens = 5
        obj._base_threshold_percent = None
        obj._log_init_summary = False
        obj._aux_context_ceiling = 999
        obj.model_thresholds = {}
        obj._config_threshold_percent = 0.5
        obj.threshold_percent = 0.5
        obj.max_tokens = 1000
        obj.threshold_tokens_cap = None
        obj.summary_target_ratio = 0.2
        obj.tail_mode = "lean"
        obj._last_real_prompt_tokens = 0
        obj._provider_omits_usage = False
        obj._ineffective_compression_count = 0
        obj._anti_thrash_recovery_deadline = None
        obj._structural_no_op_backoff_until = 0.0
        obj._consecutive_overload_aborts = 0
        obj._session_id = ""
        obj._compression_cancelled_check = None
        obj._summary_failure_cooldown_until = 0.0
        obj._last_summary_error = None
        obj._cooldown_persist_failed = False
        obj._consecutive_timeout_failures = 0
        obj._consecutive_truncation_failures = 0
        obj._verify_compaction_cleared_threshold = False
        obj._last_compression_made_progress = False
        obj.update_model(fx.get("model") or "new", int(fx.get("context_length") or 222), provider=fx.get("provider") or "p2")
        return "%s|%s" % (obj.model, obj._aux_context_ceiling)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
