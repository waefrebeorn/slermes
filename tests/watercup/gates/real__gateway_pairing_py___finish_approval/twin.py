"""twin for gateway/pairing.py:_finish_approval."""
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
    PY_FN = "_finish_approval"
    C_FN = "_finish_approval"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_finish_approval" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._dir = Path(tempfile.mkdtemp())
        obj._pending_path = lambda platform: obj._dir / "pending.json"
        obj._save_json = lambda path, data: None
        obj._reset_failed_attempts = lambda platform: None
        obj._approve_user = lambda platform, user_id, user_name="": None
        pending = {"k1": {"user_id": "u1"}}
        r = obj._finish_approval("telegram", pending, "k1", {"user_id": "u1", "user_name": "U"})
        return str(r.get("user_id")) if isinstance(r, dict) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
