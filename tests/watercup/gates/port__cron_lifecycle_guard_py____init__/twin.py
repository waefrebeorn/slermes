"""twin for cron/lifecycle_guard.py:__init__."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cron/lifecycle_guard.py"
    PY_FN = "__init__"
    C_FN = "__init__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("_LifecycleScanBudget")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "charge_text" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        obj = owner_cls()
        return str(obj.bytes_remaining == getattr(self._mod, "_MAX_LIFECYCLE_SCAN_BYTES", None))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
