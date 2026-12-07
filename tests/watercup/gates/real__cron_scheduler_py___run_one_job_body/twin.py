"""twin for cron/scheduler.py:_run_one_job_body."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cron/scheduler.py"
    PY_FN = "_run_one_job_body"
    C_FN = "_run_one_job_body"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_create = getattr(mod, "create_execution", None)
        def _boom(*a, **kw):
            raise RuntimeError("ledger down")
        try:
            if saved_create is not None:
                mod.create_execution = _boom
            try:
                self._fn(fx.get("job") or {"id": "j1"})
                return "returned"
            except RuntimeError:
                return "raise:RuntimeError"
        finally:
            if saved_create is not None:
                mod.create_execution = saved_create

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
