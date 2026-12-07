"""twin for agent/relay_runtime.py:_clear_active."""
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
    PY_FN = "_clear_active"
    C_FN = "_clear_active"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_clear_active" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        obj._relay = None
        obj._activation = None
        return str(obj._clear_active())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
