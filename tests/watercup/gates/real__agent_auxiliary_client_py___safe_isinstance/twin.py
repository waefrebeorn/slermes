"""twin for agent/auxiliary_client.py:_safe_isinstance."""
import json
import os
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_safe_isinstance"
    C_FN = "auxc_safe_isinstance_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _types = {"str": str, "int": int, "float": float, "bool": bool, "dict": dict, "list": list, "none": type(None)}
        spec = fx.get("spec") or ""
        parts = spec.split("|")
        if len(parts) == 1:
            mt = _types.get(parts[0], parts[0])
        else:
            mt = tuple(_types.get(p, p) for p in parts)
        return "1" if self._fn(fx.get("obj"), mt) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
