"""twin for cron/scheduler.py:_teardown_cron_agent."""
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
    PY_FN = "_teardown_cron_agent"
    C_FN = "_teardown_cron_agent"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        agent = types.SimpleNamespace(close=lambda: calls.append(1))
        saved_cleanup = getattr(mod, "_run_cron_cleanup_with_timeout", None)
        try:
            if saved_cleanup is not None:
                mod._run_cron_cleanup_with_timeout = lambda cleanup, job_id=None, label=None, timeout_seconds=None: cleanup() or True
            self._fn(agent, fx.get("job_id") or "j1", timeout_seconds=0)
            return "closed" if calls else "open"
        finally:
            if saved_cleanup is not None:
                mod._run_cron_cleanup_with_timeout = saved_cleanup

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
