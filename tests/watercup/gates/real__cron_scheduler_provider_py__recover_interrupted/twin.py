"""twin for cron/scheduler_provider.py:recover_interrupted."""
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
    PY_FN = "recover_interrupted"
    C_FN = "recover_interrupted"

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
            saved = sys.modules.get("cron.executions")
            fake = types.ModuleType("cron.executions")
            fake.recover_interrupted_executions = lambda: 7
            try:
                sys.modules["cron.executions"] = fake
                return "%d" % obj.recover_interrupted()
            finally:
                if saved is None:
                    sys.modules.pop("cron.executions", None)
                else:
                    sys.modules["cron.executions"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
