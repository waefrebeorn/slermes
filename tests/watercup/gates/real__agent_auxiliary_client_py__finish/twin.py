"""twin for agent/auxiliary_client.py:finish."""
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
    PY_FN = "finish"
    C_FN = "finish"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_timing = getattr(mod, "_notify_aux_timing_response", None)
        saved_prog = getattr(mod, "_notify_aux_progress", None)
        try:
            if saved_timing is not None:
                mod._notify_aux_timing_response = lambda *a, **kw: None
            if saved_prog is not None:
                mod._notify_aux_progress = lambda *a, **kw: None
            acc = mod._ChatStreamAccumulator(model="m")
            acc.feed(types.SimpleNamespace(id="c1", model="m", choices=[types.SimpleNamespace(finish_reason="stop", delta=types.SimpleNamespace(content="Hi"))]))
            r = acc.finish()
            try:
                return str(r.choices[0].message.content)
            except Exception:
                return type(r).__name__
        finally:
            if saved_timing is not None:
                mod._notify_aux_timing_response = saved_timing
            if saved_prog is not None:
                mod._notify_aux_progress = saved_prog

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
