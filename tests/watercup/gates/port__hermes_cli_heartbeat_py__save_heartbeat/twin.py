"""twin for hermes_cli/heartbeat.py:save_heartbeat."""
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
    PY_FN = "save_heartbeat"
    C_FN = "hb_save_heartbeat"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            import importlib as _il
            _il.reload(mod)
            StateCls = vars(mod).get("HeartbeatState")
            class _Meta:
                def __init__(self):
                    self.d = {}
                def set(self, k, v):
                    self.d[k] = v
            class _DB:
                def __init__(self):
                    self.state_meta = _Meta()
            db = _DB()
            mod._get_session_db = lambda: db
            st = StateCls(prompt="check inbox", interval_seconds=600, status="active", created_at=1000.0, last_fired_at=0.0, fire_count=0)
            mod.save_heartbeat("s1", st)
            mod.save_heartbeat("", st)
            return "%s:%s:%d" % (list(db.state_meta.d.keys())[0], "check inbox" in db.state_meta.d["heartbeat:s1"], len(db.state_meta.d))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
