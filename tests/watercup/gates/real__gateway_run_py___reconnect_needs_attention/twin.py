"""twin for gateway/run.py:_reconnect_needs_attention."""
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
    PY_FN = "_reconnect_needs_attention"
    C_FN = "gw_reconnect_attention_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._reconnect_attention_after_secs
        info = {}
        if fx.get("queued_at") is not None:
            info["queued_at"] = fx.get("queued_at")
        try:
            mod._reconnect_attention_after_secs = lambda: fx.get("threshold") or 0.0
            had = "queued_at" in info
            r = self._fn(info, fx.get("now") or 0.0)
            if (fx.get("threshold") or 0.0) > 0 and not had:
                return "0:restamped"
            return "1" if r else "0"
        finally:
            mod._reconnect_attention_after_secs = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
