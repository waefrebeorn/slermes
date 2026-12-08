"""twin for cron/scheduler_provider.py:_note_tick_failure."""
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
    PY_FN = "_note_tick_failure"
    C_FN = "_note_tick_failure"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = sys.modules.get("cron.scheduler")
            fake = types.ModuleType("cron.scheduler")
            reclaimed = []
            fake._is_fd_exhaustion = lambda exc: getattr(exc, "errno", None) == 24
            fake._reclaim_fds_best_effort = lambda: reclaimed.append("reclaimed")
            try:
                sys.modules["cron.scheduler"] = fake
                a = mod._note_tick_failure(OSError(24, "EMFILE"), 2)
                b = mod._note_tick_failure(ValueError("nope"), 5)
                return "%s:%s:%s" % (a, b, reclaimed)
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
