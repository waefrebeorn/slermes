"""twin for gateway/pairing.py:generate_code."""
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
    PY_FN = "generate_code"
    C_FN = "generate_code"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "generate_code" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._dir = Path(tempfile.mkdtemp())
        obj._locked = lambda: contextlib.nullcontext()
        obj._cleanup_expired = lambda platform: None
        obj._is_locked_out = lambda platform: True
        obj._is_rate_limited = lambda platform, user_id: False
        r = obj.generate_code(fx.get("platform") or "telegram", fx.get("user_id") or "u1")
        return "None" if r is None else "value:%s" % r

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
