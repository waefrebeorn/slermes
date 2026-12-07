"""twin for gateway/session.py:list_sessions."""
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
    PY_FN = "list_sessions"
    C_FN = "list_sessions"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "list_sessions" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._lock = threading.RLock()
        obj._entries = {}
        obj._entry_locked = lambda key: None
        obj._ensure_loaded_locked = lambda: None
        r = obj.list_sessions()
        return "count:%d" % len(r) if isinstance(r, list) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
