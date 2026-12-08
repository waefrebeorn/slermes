"""twin for cron/scheduler_provider.py:supports_force_fire."""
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
    PY_FN = "supports_force_fire"
    C_FN = "supports_force_fire"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Base = vars(mod).get("CronScheduler")
            class _Modern(Base):
                @property
                def name(self):
                    return "modern"
                def start(self, stop_event, **kw):
                    return None
            class _Legacy(Base):
                @property
                def name(self):
                    return "legacy"
                def start(self, stop_event, **kw):
                    return None
                def fire_due(self, job_id):
                    return True
            return "%s:%s" % (_Modern().supports_force_fire, _Legacy().supports_force_fire)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
