"""twin for hermes_cli/heartbeat.py:from_json."""
import json
import logging
import os
import re
import sqlite3
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/heartbeat.py"
    PY_FN = "from_json"
    C_FN = "hb_state_from_json"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            StateCls = vars(self._mod).get("HeartbeatState")
            raw = json.dumps({"prompt": "p", "interval_seconds": 600, "status": "paused", "created_at": 1000, "last_fired_at": 2000, "fire_count": 3})
            a = StateCls.from_json(raw)
            b = StateCls.from_json("{}")
            return "%s:%d:%s:%d|%s:%d:%s" % (a.prompt, a.interval_seconds, a.status, a.fire_count, b.prompt == "", b.interval_seconds, b.status)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
