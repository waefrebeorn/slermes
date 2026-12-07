"""twin for agent/auxiliary_client.py:_notify_aux_timing_response."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_notify_aux_timing_response"
    C_FN = "*auxc_tick_hook_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod._aux_provider_response, "hook", None)
        def _hook(*a, **kw):
            if fx.get("raises"):
                raise RuntimeError("boom")
        try:
            if not fx.get("install"):
                return "none"
            mod._aux_provider_response.hook = _hook
            self._fn()
            return "swallowed" if fx.get("raises") else "called"
        finally:
            mod._aux_provider_response.hook = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
