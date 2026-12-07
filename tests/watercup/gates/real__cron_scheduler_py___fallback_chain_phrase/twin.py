"""twin for cron/scheduler.py:_fallback_chain_phrase."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cron/scheduler.py"
    PY_FN = "_fallback_chain_phrase"
    C_FN = "_fallback_chain_phrase"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_pin = getattr(mod, "_job_route_pinned", None)
        try:
            if saved_pin is not None:
                mod._job_route_pinned = lambda job: bool(fx.get("pinned"))
            r = self._fn(fx.get("job"))
            return "pinned" if r.startswith("This job is pinned") else "other:%s" % r[:24]
        finally:
            if saved_pin is not None:
                mod._job_route_pinned = saved_pin

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
