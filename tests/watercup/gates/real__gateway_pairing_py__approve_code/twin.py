"""twin for gateway/pairing.py:approve_code."""
import contextlib
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/pairing.py"
    PY_FN = "approve_code"
    C_FN = "approve_code"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "approve_code" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._dir = Path(tempfile.mkdtemp())
        obj._locked = lambda: contextlib.nullcontext()
        obj._cleanup_expired = lambda platform: None
        obj._is_locked_out = lambda platform: False
        obj._pending_path = lambda platform: obj._dir / "pending.json"
        obj._load_json = lambda path: {}
        obj._record_failed_attempt = lambda platform: None
        r = obj.approve_code(fx.get("platform") or "telegram", fx.get("code") or "123456")
        return "None" if r is None else "value:%s" % r.get("user_id", "?")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
