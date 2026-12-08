"""twin for cron/scheduler_provider.py:scheduler_for_profile_mode."""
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
    PY_FN = "scheduler_for_profile_mode"
    C_FN = "scheduler_for_profile_mode"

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
            InProc = vars(mod).get("InProcessCronScheduler")
            f = mod.scheduler_for_profile_mode
            a = f(obj, multiplex_profiles=False)
            b = f(obj, multiplex_profiles=True)
            c = f(InProc(), multiplex_profiles=True)
            return "%s:%s:%s" % (a is obj, type(b).__name__, type(c).__name__)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
