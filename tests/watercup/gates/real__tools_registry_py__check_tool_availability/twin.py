"""twin for tools/registry.py:check_tool_availability."""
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
    PY_FN = "check_tool_availability"
    C_FN = "check_tool_availability"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "check_tool_availability" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        import threading as _th
        obj._lock = _th.Lock()
        e = types.SimpleNamespace(name="a", toolset="ts", check_fn=None)
        obj._tools = {"a": e}
        obj._scoped_tools = {}
        obj.current_scope_key = lambda: None
        r = obj.check_tool_availability(fx.get("name") or "a")
        return ",".join(r[0]) if isinstance(r, tuple) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
