"""twin for cli.py:__str__."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "__str__"
    C_FN = "__str__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        found = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "__str__" in vars(_v) and getattr(_v, "__module__", "") == "cli":
                found = _v
                break
        if found is None:
            return "noclass"
        obj = object.__new__(found)
        try:
            object.__setattr__(obj, "text", fx.get("text") or "hello-text")
        except Exception:
            obj.text = fx.get("text") or "hello-text"
        return str(obj)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
