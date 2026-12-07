"""twin for gateway/pairing.py:is_approved."""
import contextlib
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
    PY_MODULE = "gateway/pairing.py"
    PY_FN = "is_approved"
    C_FN = "is_approved"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "is_approved" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._dir = Path(tempfile.mkdtemp())
        obj._lock = threading.RLock()
        obj._load_approved = lambda platform: {}
        return str(obj.is_approved(fx.get("platform") or "telegram", fx.get("user_id") or "u1"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
