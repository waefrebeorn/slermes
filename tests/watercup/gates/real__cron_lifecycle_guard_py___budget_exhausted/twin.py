"""twin for cron/lifecycle_guard.py:_budget_exhausted."""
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
    PY_FN = "_budget_exhausted"
    C_FN = "_budget_exhausted"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        budget = types.SimpleNamespace(refusal=None)
        r = self._fn(budget, fx.get("what") or "text", int(fx.get("depth") or 3))
        return "%s|%s" % (r, budget.refusal)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
