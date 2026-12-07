"""twin for cron/lifecycle_guard.py:_contains_unsafe_gateway_action."""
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
    PY_FN = "_contains_unsafe_gateway_action"
    C_FN = "_contains_unsafe_gateway_action"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        budget_cls = vars(self._mod).get("_LifecycleScanBudget")
        budget = budget_cls() if budget_cls is not None else types.SimpleNamespace()
        try:
            r = self._fn(fx.get("command") or "echo hi", cwd=fx.get("cwd"), depth=int(fx.get("depth") or 0), visited=set(), budget=budget)
            return str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
