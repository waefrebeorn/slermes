"""twin for gateway/session.py:set_model_override."""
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
    PY_MODULE = "gateway/session.py"
    PY_FN = "set_model_override"
    C_FN = "set_model_override"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "set_model_override" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._lock = threading.RLock()
        obj._entries = {}
        obj._entry_locked = lambda key: None
        try:
            r = obj.set_model_override("nope", {"model": "m"})
            return "returned" if r is None else "value"
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
