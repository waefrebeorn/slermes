"""twin for agent/checkpoints/manager.py:_take."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/checkpoints/manager.py"
    PY_FN = "_take"
    C_FN = "_take"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_take" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        mod = self._mod
        saved_path = getattr(mod, "_store_path", None)
        saved_init = getattr(mod, "_init_store", None)
        base = Path(tempfile.mkdtemp())
        obj = object.__new__(owner_cls)
        try:
            if saved_path is not None:
                mod._store_path = lambda base=None: base / "store" if base else Path(tempfile.mkdtemp()) / "store"
            if saved_init is not None:
                mod._init_store = lambda store, working_dir: "init failed"
            r = obj._take(str(base), "test")
            return str(r)
        finally:
            if saved_path is not None:
                mod._store_path = saved_path
            if saved_init is not None:
                mod._init_store = saved_init

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
