"""twin for agent/moa_loop.py:last_reference_metrics."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/moa_loop.py"
    PY_FN = "last_reference_metrics"
    C_FN = "last_reference_metrics"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "last_reference_metrics" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._last_reference_metrics = None
        obj.chat = types.SimpleNamespace(completions=types.SimpleNamespace(last_reference_metrics=lambda: None))
        r = obj.last_reference_metrics()
        return "None" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
