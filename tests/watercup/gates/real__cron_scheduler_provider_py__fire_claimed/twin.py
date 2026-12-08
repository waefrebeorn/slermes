"""twin for cron/scheduler_provider.py:fire_claimed."""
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
    PY_FN = "fire_claimed"
    C_FN = "fire_claimed"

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
            saved = sys.modules.get("cron.scheduler")
            fake = types.ModuleType("cron.scheduler")
            seen = []
            fake.run_one_job = lambda job, adapters=None, loop=None, cancel_event=None: seen.append(job.get("id"))
            try:
                sys.modules["cron.scheduler"] = fake
                r = obj.fire_claimed({"id": "job-9"})
                return "%s:%s" % (r, seen)
            finally:
                if saved is None:
                    sys.modules.pop("cron.scheduler", None)
                else:
                    sys.modules["cron.scheduler"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
