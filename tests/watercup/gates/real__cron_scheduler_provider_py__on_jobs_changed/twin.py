"""twin for cron/scheduler_provider.py:on_jobs_changed."""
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
    PY_FN = "on_jobs_changed"
    C_FN = "on_jobs_changed"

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
            r = _P().on_jobs_changed()
            return "%s:%s" % (type(r).__name__, r is None)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
