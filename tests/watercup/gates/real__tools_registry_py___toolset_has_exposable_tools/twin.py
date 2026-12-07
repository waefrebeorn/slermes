"""twin for tools/registry.py:_toolset_has_exposable_tools."""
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
    PY_FN = "_toolset_has_exposable_tools"
    C_FN = "_toolset_has_exposable_tools"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_toolset_has_exposable_tools" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        e1 = types.SimpleNamespace(toolset="ts", check_fn=None)
        e2 = types.SimpleNamespace(toolset="other", check_fn=None)
        r = obj._toolset_has_exposable_tools(fx.get("toolset") or "ts", [e1, e2])
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
