"""twin for tools/registry.py:restore_registration."""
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
    PY_FN = "restore_registration"
    C_FN = "restore_registration"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "restore_registration" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        cur = types.SimpleNamespace(name="a", toolset="ts")
        prev = types.SimpleNamespace(name="a", toolset="ts")
        obj._tools = {"a": cur}
        obj._scoped_tools = {}
        obj._generation = 0
        import threading as _th
        obj._lock = _th.Lock()
        snap = obj.snapshot_registration("a")
        r = obj.restore_registration("a", cur, prev)
        return "%s|%s" % (r, "prev" if obj._tools.get("a") is prev else "other")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
