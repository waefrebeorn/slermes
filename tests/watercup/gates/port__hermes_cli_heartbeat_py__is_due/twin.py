"""twin for hermes_cli/heartbeat.py:is_due."""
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
    PY_FN = "is_due"
    C_FN = "hb_state_is_due"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            StateCls = vars(self._mod).get("HeartbeatState")
            st = StateCls(prompt="p", interval_seconds=600, status="active", created_at=1000.0, last_fired_at=1000.0, fire_count=0)
            a = st.is_due(now=1500.0)
            b = st.is_due(now=1600.0)
            st.status = "paused"
            c = st.is_due(now=9999.0)
            st.status = "active"
            st.interval_seconds = 0
            d = st.is_due(now=9999.0)
            return "%s:%s:%s:%s" % (a, b, c, d)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
