"""twin for tools/environments/local.py:_additional_profile_scoped_passthrough_names."""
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
    PY_MODULE = "tools/environments/local.py"
    PY_FN = "_additional_profile_scoped_passthrough_names"
    C_FN = "_additional_profile_scoped_passthrough_names"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        for _k in list(os.environ):
            if _k.startswith("BUZZ_"):
                os.environ.pop(_k, None)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_additional_profile_scoped_passthrough_names" in vars(_v):
                if getattr(_v, "__abstractmethods__", None):
                    continue
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj.env = {}
        r = obj._additional_profile_scoped_passthrough_names()
        return "count:%d" % len(r) if isinstance(r, tuple) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
