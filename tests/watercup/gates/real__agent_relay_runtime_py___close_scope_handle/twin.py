"""twin for agent/relay_runtime.py:_close_scope_handle."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_runtime.py"
    PY_FN = "_close_scope_handle"
    C_FN = "_close_scope_handle"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_close_scope_handle" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        r = obj._close_scope_handle(types.SimpleNamespace(), None)
        return "None" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
