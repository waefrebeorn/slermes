"""twin for agent/auxiliary_client.py:_notify_aux_progress."""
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
    PY_FN = "_notify_aux_progress"
    C_FN = "aux__notify_aux_progress"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        saved = getattr(mod._aux_progress, "hook", None)
        def _hook(*a, **kw):
            calls.append(1)
            if fx.get("raises"):
                raise RuntimeError("boom")
        try:
            mod._aux_progress.hook = _hook if fx.get("install") else None
            for _ in range(int(fx.get("calls") or 0)):
                self._fn()
            return "%d" % len(calls)
        finally:
            mod._aux_progress.hook = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
