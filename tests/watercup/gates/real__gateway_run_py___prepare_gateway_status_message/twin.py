"""twin for gateway/run.py:_prepare_gateway_status_message."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_prepare_gateway_status_message"
    C_FN = "*gw_prepare_status_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.run_status_filter as _rf
        saved_hidden = getattr(mod, "hidden_outside_dm", None) or _rf.hidden_outside_dm
        saved_term = getattr(mod, "is_terminal_failure_status", None) or _rf.is_terminal_failure_status
        saved_notices = mod._gateway_compression_progress_notices_enabled
        saved_noisy = mod._TELEGRAM_NOISY_STATUS_RE
        saved_comp = mod._COMPRESSION_PROGRESS_STATUS_RE
        saved_raw = mod._gateway_surface_passes_raw_text
        saved_looks = mod._looks_like_gateway_provider_error
        try:
            mod.hidden_outside_dm = lambda ct, m: bool(fx.get("hidden"))
            mod.is_terminal_failure_status = lambda m: bool(fx.get("terminal"))
            mod._gateway_compression_progress_notices_enabled = lambda: bool(fx.get("notices"))
            mod._gateway_surface_passes_raw_text = lambda p: bool(fx.get("raw"))
            mod._looks_like_gateway_provider_error = lambda t: bool(fx.get("looks_like"))
            import re as _re
            mod._TELEGRAM_NOISY_STATUS_RE = _re.compile("ZZZ_NOISY_ZZZ") if fx.get("noisy") else _re.compile("ZZZ_NEVER_MATCH")
            mod._COMPRESSION_PROGRESS_STATUS_RE = _re.compile("ZZZ_NOISY_ZZZ") if fx.get("compression") else _re.compile("ZZZ_NEVER_MATCH")
            r = self._fn(fx.get("platform") or "", fx.get("event") or "x", fx.get("message") or "", fx.get("chat_type") or "dm")
            return "none" if r is None else r
        finally:
            mod.hidden_outside_dm = saved_hidden
            mod.is_terminal_failure_status = saved_term
            mod._gateway_compression_progress_notices_enabled = saved_notices
            mod._TELEGRAM_NOISY_STATUS_RE = saved_noisy
            mod._COMPRESSION_PROGRESS_STATUS_RE = saved_comp
            mod._gateway_surface_passes_raw_text = saved_raw
            mod._looks_like_gateway_provider_error = saved_looks

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
