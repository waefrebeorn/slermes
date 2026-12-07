"""twin for agent/context_compressor.py:_pinned_summary_call_kwargs."""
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
    PY_FN = "_pinned_summary_call_kwargs"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod.take_pinned_summary_route
        try:
            mod.take_pinned_summary_route = lambda: dict(fx.get("route") or {})
            r = self._fn()
            return "|".join("%s=%s" % (k, v) for k, v in r.items())
        finally:
            mod.take_pinned_summary_route = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
