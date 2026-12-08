"""twin for cron/scheduler_provider.py:provider_supports_force_fire."""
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
    PY_FN = "provider_supports_force_fire"
    C_FN = "provider_supports_force_fire"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            f = mod.provider_supports_force_fire
            a = f(types.SimpleNamespace(fire_due=lambda job_id, force=False: True))
            b = f(types.SimpleNamespace(fire_due=lambda job_id: True))
            c = f(types.SimpleNamespace(fire_due=lambda **kw: True))
            return "%s:%s:%s" % (a, b, c)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
