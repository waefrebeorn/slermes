"""twin for hermes_cli/heartbeat.py:to_json."""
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
    PY_FN = "to_json"
    C_FN = "hb_state_to_json"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            StateCls = vars(self._mod).get("HeartbeatState")
            st = StateCls(prompt="p", interval_seconds=600, status="active", created_at=1000.0, last_fired_at=0.0, fire_count=3)
            return st.to_json()
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
