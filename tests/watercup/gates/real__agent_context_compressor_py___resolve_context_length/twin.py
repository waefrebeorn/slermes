"""twin for agent/context_compressor.py:_resolve_context_length."""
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
    PY_FN = "_resolve_context_length"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        R = object.__new__(_Sub)
        R.model = fx.get("model") or "m"
        R.base_url = fx.get("base_url") or ""
        R.api_key = fx.get("api_key") or ""
        R.provider = fx.get("provider") or ""
        R.custom_providers = fx.get("custom_providers")
        R._config_context_length = fx.get("config_context_length")
        R._resolved_context_length = fx.get("cached")
        R._base_threshold_percent = fx.get("base_percent") or 0.5
        calls = {"emit": 0}
        R._emit_init_summary_once = lambda: calls.__setitem__("emit", calls["emit"] + 1)
        R._effective_threshold_percent = lambda total, pct: pct
        saved_len = mod.get_model_context_length
        saved_def = mod.last_defaulted_context_length
        try:
            mod.get_model_context_length = lambda *a, **kw: fx.get("resolved")
            mod.last_defaulted_context_length = lambda: fx.get("defaulted")
            return str(R._resolve_context_length())
        finally:
            mod.get_model_context_length = saved_len
            mod.last_defaulted_context_length = saved_def

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
