"""twin for agent/conversation_compression.py:_emit_progress_status."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_compression.py"
    PY_FN = "_emit_progress_status"
    C_FN = "_emit_progress_status"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        owner_cls = None
        for _v in vars(mod).values():
            if isinstance(_v, type) and "_emit_progress_status" in vars(_v):
                owner_cls = _v
                break
        calls = []
        obj = object.__new__(owner_cls)
        obj._emit_client_status = bool(fx.get("enabled"))
        obj._agent = types.SimpleNamespace(_emit_status=lambda *a, **kw: calls.append(a[0] if a else ""))
        obj._emit_progress_status()
        return "emitted" if calls else "silent"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
