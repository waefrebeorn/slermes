"""twin for tools/registry.py:deregister."""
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
    PY_FN = "deregister"
    C_FN = "deregister"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "deregister" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        import threading as _th
        obj._lock = _th.RLock()
        e = types.SimpleNamespace(name="a", toolset="ts", handler=lambda: None)
        obj._tools = {"a": e}
        obj._scoped_tools = {}
        obj._generation = 0
        try:
            obj.deregister(fx.get("name") or "a")
        except Exception:
            pass
        return "removed" if "a" not in obj._tools else "kept"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
