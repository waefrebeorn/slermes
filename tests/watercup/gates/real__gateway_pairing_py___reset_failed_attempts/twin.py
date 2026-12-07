"""twin for gateway/pairing.py:_reset_failed_attempts."""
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
    PY_FN = "_reset_failed_attempts"
    C_FN = "_reset_failed_attempts"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_reset_failed_attempts" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        limits = {"_failures:telegram": 3}
        obj = object.__new__(owner_cls)
        obj._limits = lambda: limits
        obj._save_limits = lambda data: None
        obj._reset_failed_attempts(fx.get("platform") or "telegram")
        return "fails:%s" % limits.get("_failures:telegram")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
