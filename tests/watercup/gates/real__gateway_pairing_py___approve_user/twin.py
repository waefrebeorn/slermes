"""twin for gateway/pairing.py:_approve_user."""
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
    PY_FN = "_approve_user"
    C_FN = "_approve_user"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_approve_user" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        mod = self._mod
        saved_sync = getattr(mod, "_sync_allowlist_add", None)
        obj = object.__new__(owner_cls)
        obj._dir = Path(tempfile.mkdtemp())
        store = {"data": None}
        obj._load_json = lambda path: {}
        obj._save_json = lambda path, data: store.__setitem__("data", data)
        try:
            if saved_sync is not None:
                mod._sync_allowlist_add = lambda *a, **kw: None
            obj._approve_user(fx.get("platform") or "telegram", fx.get("user_id") or "u1")
            return "count:%d" % len(store["data"] or {})
        finally:
            if saved_sync is not None:
                mod._sync_allowlist_add = saved_sync

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
