"""twin for cron/lifecycle_guard.py:charge_path."""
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
    PY_FN = "charge_path"
    C_FN = "charge_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("_LifecycleScanBudget")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "charge_path" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj.paths_remaining = 5
        r = obj.charge_path()
        return "%s|%s" % (r, obj.paths_remaining)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
