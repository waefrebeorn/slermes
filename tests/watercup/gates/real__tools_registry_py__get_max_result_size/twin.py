"""twin for tools/registry.py:get_max_result_size."""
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
    PY_FN = "get_max_result_size"
    C_FN = "get_max_result_size"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "get_max_result_size" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        e = types.SimpleNamespace(name="a", max_result_size_chars=1234.0)
        obj._tools = {"a": e}
        obj._scoped_tools = {}
        import threading as _th
        obj._lock = _th.RLock()
        r = obj.get_max_result_size(fx.get("name") or "a", 0)
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
