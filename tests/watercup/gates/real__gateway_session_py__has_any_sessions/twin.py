"""twin for gateway/session.py:has_any_sessions."""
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
    PY_MODULE = "gateway/session.py"
    PY_FN = "has_any_sessions"
    C_FN = "has_any_sessions"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "has_any_sessions" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._lock = threading.RLock()
        obj._entries = {}
        obj._entry_locked = lambda key: None
        obj._scoped_persistence = lambda: None
        obj._ensure_loaded_locked = lambda: None
        return str(obj.has_any_sessions())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
