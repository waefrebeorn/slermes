"""twin for gateway/run.py:_normalize_empty_agent_response."""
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
    PY_FN = "_normalize_empty_agent_response"
    C_FN = "gw_normalize_empty_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_ov = mod.is_context_overflow_failure_result
        try:
            mod.is_context_overflow_failure_result = lambda r, hl=0: bool(fx.get("overflow"))
            return self._fn(fx.get("result") or {}, fx.get("response") or "", history_len=fx.get("history_len") or 0)
        finally:
            mod.is_context_overflow_failure_result = saved_ov

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
