"""twin for agent/relay_runtime.py:close_session."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_runtime.py"
    PY_FN = "close_session"
    C_FN = "close_session"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "close_session" in vars(_v):
                owner_cls = _v
                break
        import contextlib as _cl
        calls = []
        obj = object.__new__(owner_cls)
        obj._operation = lambda: _cl.nullcontext()
        obj._close_session = lambda event: calls.append(event.get("session_id"))
        obj.close_session({"session_id": fx.get("session_id") or "s9"})
        return "closed" if calls == ["s9"] else "other"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
