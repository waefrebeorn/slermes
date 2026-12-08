"""twin for tools/environments/docker.py:_storage_opt_supported."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/environments/docker.py"
    PY_FN = "_storage_opt_supported"
    C_FN = "_storage_opt_supported"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_storage_opt_supported" in vars(_v):
                if getattr(_v, "__abstractmethods__", None):
                    continue
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        mod = self._mod
        saved = getattr(mod, "_storage_opt_ok", None)
        try:
            mod._storage_opt_ok = False
            try:
                r = obj._storage_opt_supported()
                return str(r)
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            mod._storage_opt_ok = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
