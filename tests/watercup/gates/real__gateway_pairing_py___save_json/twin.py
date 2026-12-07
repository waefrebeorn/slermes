"""twin for gateway/pairing.py:_save_json."""
import contextlib
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/pairing.py"
    PY_FN = "_save_json"
    C_FN = "_save_json"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_save_json" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        mod = self._mod
        saved_write = getattr(mod, "atomic_json_write", None)
        obj = object.__new__(owner_cls)
        obj._dir = Path(tempfile.mkdtemp())
        target = obj._dir / "x.json"
        try:
            if saved_write is not None:
                mod.atomic_json_write = lambda path, data, mode=0o600: path.write_text("x")
            r = obj._save_json(target, {"a": 1})
            return "written" if target.exists() else "returned" if r is None else "value"
        finally:
            if saved_write is not None:
                mod.atomic_json_write = saved_write

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
