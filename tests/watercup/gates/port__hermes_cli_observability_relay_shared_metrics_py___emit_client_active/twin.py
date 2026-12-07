"""twin for hermes_cli/observability/relay_shared_metrics.py:_emit_client_active."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/observability/relay_shared_metrics.py"
    PY_FN = "_emit_client_active"
    C_FN = "_emit_client_active"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_emit_client_active" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        calls = []
        obj = object.__new__(owner_cls)
        obj._mark = lambda *a, **kw: calls.append(1)
        obj._safe = lambda fn, *a, **kw: None
        session = types.SimpleNamespace(closing=False, lock=threading.RLock())
        obj._emit_client_active(session)
        return "marked:%d" % len(calls)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
