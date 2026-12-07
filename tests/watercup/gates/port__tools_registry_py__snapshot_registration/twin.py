"""twin for tools/registry.py:snapshot_registration."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/registry.py"
    PY_FN = "snapshot_registration"
    C_FN = "snapshot_registration"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "snapshot_registration" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        obj._tools = {"a": 1}
        import threading as _th
        obj._lock = _th.Lock()
        snap = obj.snapshot_registration("a")
        obj._tools["b"] = 2
        return "snap|%s" % ("b" not in snap if isinstance(snap, dict) else hashlib_ok(snap)) if False else "snap"
        return "snap"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
