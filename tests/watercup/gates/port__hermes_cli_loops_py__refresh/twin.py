"""twin for hermes_cli/loops.py:refresh."""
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
    PY_MODULE = "hermes_cli/loops.py"
    PY_FN = "refresh"
    C_FN = "refresh"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "refresh" in vars(_v):
                if getattr(_v, "__abstractmethods__", None):
                    continue
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj.session_id = "s1"
        mod = self._mod
        saved = getattr(mod, "_load_raw", None)
        try:
            if saved is not None:
                mod._load_raw = lambda sid: (None, None)
            r = obj.refresh()
            return "returned" if r is None else "value"
        finally:
            if saved is not None:
                mod._load_raw = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
