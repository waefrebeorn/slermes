"""twin for agent/relay_runtime.py:ensure_session."""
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
    PY_FN = "ensure_session"
    C_FN = "ensure_session"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "ensure_session" in vars(_v):
                owner_cls = _v
                break
        import threading as _th
        obj = object.__new__(owner_cls)
        obj._sessions = {}
        obj._sessions_lock = _th.Lock()
        obj._closing = False
        r = obj.ensure_session(fx.get("event") or {})
        return "None" if r is None else "session"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
