"""twin for agent/context_compressor.py:_is_summary_access_or_quota_error."""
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
    PY_FN = "_is_summary_access_or_quota_error"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        from agent.error_classifier import FailoverReason
        verdict = types.SimpleNamespace(reason=getattr(FailoverReason, fx.get("reason") or "server_error", FailoverReason.server_error))
        exc = RuntimeError(fx.get("text") or "")
        if fx.get("status_code") is not None:
            exc.status_code = fx.get("status_code")
        return "1" if self._fn(exc, verdict) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
