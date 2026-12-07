"""twin for gateway/session.py:_has_active_processes_safe."""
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
    PY_FN = "_has_active_processes_safe"
    C_FN = "_has_active_processes_safe"

    def call(self, inp, inputs, idx=0):
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_has_active_processes_safe" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._has_active_processes_fn = None
        return str(obj._has_active_processes_safe("k", context="ctx"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
