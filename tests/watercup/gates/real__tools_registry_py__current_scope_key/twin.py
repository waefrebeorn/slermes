"""twin for tools/registry.py:current_scope_key."""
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
    PY_FN = "current_scope_key"
    C_FN = "current_scope_key"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "current_scope_key" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        r = obj.current_scope_key()
        return "home" if r else "empty"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
