"""twin for tools/registry.py:get_schema."""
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
    PY_FN = "get_schema"
    C_FN = "get_schema"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "get_schema" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        import threading as _th
        obj._lock = _th.RLock()
        e = types.SimpleNamespace(name="a", schema={"name": "a", "description": "d"})
        obj._tools = {"a": e}
        obj._scoped_tools = {}
        r = obj.get_schema(fx.get("name") or "a")
        return str(r.get("name")) if isinstance(r, dict) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
