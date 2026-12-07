"""twin for tools/file_operations.py:_native_read_enabled."""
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
    PY_MODULE = "tools/file_operations.py"
    PY_FN = "_native_read_enabled"
    C_FN = "_native_read_enabled"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        os.environ["HERMES_NATIVE_FILE_READ"] = "0"
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_native_read_enabled" in vars(_v):
                if getattr(_v, "__abstractmethods__", None):
                    continue
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        try:
            r = obj._native_read_enabled()
            return str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
