"""twin for tools/registry.py:register_toolset_alias."""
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
    PY_FN = "register_toolset_alias"
    C_FN = "register_toolset_alias"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "register_toolset_alias" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        import threading as _th
        obj._lock = _th.RLock()
        obj._toolset_aliases = {}
        obj._tools = {}
        obj.register_toolset_alias(fx.get("alias") or "al", fx.get("toolset") or "ts")
        return "aliased" if obj._toolset_aliases.get("al") == "ts" else "other"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
