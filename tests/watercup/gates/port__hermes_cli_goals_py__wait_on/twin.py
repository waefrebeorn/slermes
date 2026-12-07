"""twin for hermes_cli/goals.py:wait_on."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/goals.py"
    PY_FN = "wait_on"
    C_FN = "wait_on"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "wait_on" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        mod = self._mod
        saved_alive = getattr(mod, "_pid_alive", None)
        obj = object.__new__(owner_cls)
        obj._require_active = lambda: None
        try:
            if saved_alive is not None:
                mod._pid_alive = lambda pid: False
            try:
                r = obj.wait_on(int(fx.get("pid") or 999999))
                return "ok:%s" % r
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved_alive is not None:
                mod._pid_alive = saved_alive

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
