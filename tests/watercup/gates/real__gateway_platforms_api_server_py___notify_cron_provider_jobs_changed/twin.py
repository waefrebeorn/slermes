"""twin for gateway/platforms/api_server.py:_notify_cron_provider_jobs_changed."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/api_server.py"
    PY_FN = "_notify_cron_provider_jobs_changed"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import cron.scheduler as _sched
        calls = []
        def _notify():
            calls.append(1)
            if fx.get("raises"):
                raise RuntimeError("notify boom")
        saved = getattr(_sched, "_notify_provider_jobs_changed", None)
        try:
            _sched._notify_provider_jobs_changed = _notify
            self._fn()
            return "notified" if calls else "silent"
        finally:
            if saved is None:
                if hasattr(_sched, "_notify_provider_jobs_changed"):
                    delattr(_sched, "_notify_provider_jobs_changed")
            else:
                _sched._notify_provider_jobs_changed = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
