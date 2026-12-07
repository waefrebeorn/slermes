"""twin for cron/scheduler.py:_notify_provider_jobs_changed."""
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
    PY_FN = "_notify_provider_jobs_changed"
    C_FN = "_notify_provider_jobs_changed"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("cron.scheduler_provider")
        calls = []
        stub.resolve_cron_scheduler = lambda: types.SimpleNamespace(on_jobs_changed=lambda: calls.append(1))
        saved_sp = sys.modules.get("cron.scheduler_provider")
        try:
            sys.modules["cron.scheduler_provider"] = stub
            self._fn()
            return "notified" if calls else "silent"
        finally:
            if saved_sp is None:
                sys.modules.pop("cron.scheduler_provider", None)
            else:
                sys.modules["cron.scheduler_provider"] = saved_sp

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
