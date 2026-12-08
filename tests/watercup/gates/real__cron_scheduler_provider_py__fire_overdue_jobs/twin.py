"""twin for cron/scheduler_provider.py:fire_overdue_jobs."""
import io
import json
import logging
import os
import queue
import re
import sqlite3
import sys
import tempfile
import threading
import time
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cron/scheduler_provider.py"
    PY_FN = "fire_overdue_jobs"
    C_FN = "fire_overdue_jobs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import contextlib as _ctxmod
            from datetime import datetime as _dt, timezone as _tz, timedelta as _td
            mod = self._mod
            InProc = vars(mod).get("InProcessCronScheduler")
            a = mod.fire_overdue_jobs(InProc())
            saved_jobs = sys.modules.get("cron.jobs")
            fake = types.ModuleType("cron.jobs")
            now = _dt(2026, 5, 1, 12, 0, 0, tzinfo=_tz.utc)
            jobs = [
                {"id": "rec1", "name": "Rec", "next_run_at": (now - _td(seconds=7200)).isoformat(), "schedule": {"kind": "cron"}, "enabled": True},
                {"id": "future1", "name": "Fut", "next_run_at": (now + _td(seconds=7200)).isoformat(), "schedule": {"kind": "cron"}, "enabled": True},
                {"id": "once1", "name": "Once", "next_run_at": (now - _td(seconds=7200)).isoformat(), "schedule": {"kind": "once"}, "enabled": True},
            ]
            fake.load_jobs = lambda: jobs
            fake.is_job_runnable = lambda j: j.get("enabled", True)
            fake._ensure_aware = lambda dt: dt
            fake._hermes_now = lambda: now
            fake._elapsed_seconds = lambda n, d: (n - d).total_seconds()
            fake.ONESHOT_GRACE_SECONDS = 3600
            done = threading.Event()
            claimed_ids = []
            class _Prov:
                name = "ext"
                def claim_fire(self, job_id, **kw):
                    claimed_ids.append(job_id)
                    return {"id": job_id}
                def fire_claimed(self, claimed, adapters=None, loop=None):
                    done.set()
                    return True
            orig_grace = mod._misfire_grace_minutes
            try:
                sys.modules["cron.jobs"] = fake
                mod._misfire_grace_minutes = lambda: 10.0
                fired = mod.fire_overdue_jobs(_Prov())
                done.wait(timeout=2.0)
                return "%s:%s:%d" % (a, fired, len(claimed_ids))
            finally:
                mod._misfire_grace_minutes = orig_grace
                if saved_jobs is None:
                    sys.modules.pop("cron.jobs", None)
                else:
                    sys.modules["cron.jobs"] = saved_jobs
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
