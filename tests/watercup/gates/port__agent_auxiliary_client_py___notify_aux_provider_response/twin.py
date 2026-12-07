"""twin for agent/auxiliary_client.py:_notify_aux_provider_response."""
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
    PY_FN = "_notify_aux_provider_response"
    C_FN = "auxc_tick_hook_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_t = getattr(mod._aux_provider_response, "hook", None)
        saved_p = getattr(mod._aux_progress, "hook", None)
        def _mk(raises):
            def _h(*a, **kw):
                if raises:
                    raise RuntimeError("boom")
            return _h
        try:
            mod._aux_provider_response.hook = _mk(fx.get("timing_raises")) if fx.get("timing_install") else None
            mod._aux_progress.hook = _mk(fx.get("progress_raises")) if fx.get("progress_install") else None
            self._fn()
            r1 = "none" if not fx.get("timing_install") else ("swallowed" if fx.get("timing_raises") else "called")
            r2 = "none" if not fx.get("progress_install") else ("swallowed" if fx.get("progress_raises") else "called")
            return r1 + "," + r2
        finally:
            mod._aux_provider_response.hook = saved_t
            mod._aux_progress.hook = saved_p

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
