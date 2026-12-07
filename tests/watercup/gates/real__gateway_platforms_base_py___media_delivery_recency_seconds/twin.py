"""twin for gateway/platforms/base.py:_media_delivery_recency_seconds."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "_media_delivery_recency_seconds"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.media_policy as _mp
        saved = (_mp.media_delivery_trust_recent, _mp.media_delivery_trust_recent_seconds)
        try:
            _mp.media_delivery_trust_recent = lambda: bool(fx.get("trust"))
            _mp.media_delivery_trust_recent_seconds = lambda: fx.get("custom") or ""
            return "%g" % self._fn()
        finally:
            (_mp.media_delivery_trust_recent, _mp.media_delivery_trust_recent_seconds) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
