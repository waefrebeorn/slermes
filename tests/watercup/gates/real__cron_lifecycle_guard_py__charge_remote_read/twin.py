"""twin for cron/lifecycle_guard.py:charge_remote_read."""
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
    PY_FN = "charge_remote_read"
    C_FN = "charge_remote_read"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("_LifecycleScanBudget")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "charge_remote_read" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj.remote_reads_remaining = 1
        r = obj.charge_remote_read()
        return "%s|%s" % (r, obj.remote_reads_remaining)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
