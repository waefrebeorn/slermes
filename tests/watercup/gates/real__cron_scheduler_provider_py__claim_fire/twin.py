"""twin for cron/scheduler_provider.py:claim_fire."""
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
    PY_FN = "claim_fire"
    C_FN = "claim_fire"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Base = vars(mod).get("CronScheduler")
            class _P(Base):
                @property
                def name(self):
                    return "probe"
                def start(self, stop_event, **kw):
                    return None
            obj = _P()
            saved = {k: sys.modules.get(k) for k in ("cron.executions", "cron.jobs", "hermes_cli.profiles_run_elsewhere")}
            exmod = types.ModuleType("cron.executions")
            finished = []
            exmod.create_execution = lambda job_id, source=None: {"id": "exec-1"}
            exmod.finish_execution = lambda eid, success=True, error=None: finished.append((eid, success))
            exmod.set_execution_occurrence = lambda eid, occ: finished.append(("occ", occ))
            jobsmod = types.ModuleType("cron.jobs")
            claim_seen = {}
            def _claim(job_id, **kw):
                claim_seen.update(kw)
                return {"id": job_id, "_scheduled_instant": "2026-01-01T00:00:00Z"}
            jobsmod.claim_job_for_fire = _claim
            elsemod = types.ModuleType("hermes_cli.profiles_run_elsewhere")
            elsemod.run_elsewhere_for_home = lambda home: None
            try:
                sys.modules["cron.executions"] = exmod
                sys.modules["cron.jobs"] = jobsmod
                sys.modules["hermes_cli.profiles_run_elsewhere"] = elsemod
                claimed = obj.claim_fire("job-1", force=True, occurrence="slot-1")
                jobsmod.claim_job_for_fire = lambda job_id, **kw: (_ for _ in ()).throw(RuntimeError("claim boom"))
                err = "none"
                try:
                    obj.claim_fire("job-2")
                except RuntimeError:
                    err = "RuntimeError"
                return "%s:%s:%s:%s" % (claimed.get("execution_id") if claimed else "-", claim_seen.get("force"), claim_seen.get("occurrence"), err)
            finally:
                for _k, _v in saved.items():
                    if _v is None:
                        sys.modules.pop(_k, None)
                    else:
                        sys.modules[_k] = _v
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
