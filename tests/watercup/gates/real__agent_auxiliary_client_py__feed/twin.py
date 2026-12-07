"""twin for agent/auxiliary_client.py:feed."""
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
    PY_FN = "feed"
    C_FN = "feed"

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
            chunk = types.SimpleNamespace(id="c1", model="m", choices=[types.SimpleNamespace(finish_reason="stop", delta=types.SimpleNamespace(content="Hi"))])
            r = acc.feed(chunk)
            return "%s:%s" % (r, ",".join(acc.content_parts))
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
