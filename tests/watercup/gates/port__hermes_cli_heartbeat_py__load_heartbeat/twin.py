"""twin for hermes_cli/heartbeat.py:load_heartbeat."""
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
    PY_FN = "load_heartbeat"
    C_FN = "hb_load_heartbeat"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            import importlib as _il
            _il.reload(mod)
            StateCls = vars(mod).get("HeartbeatState")
            class _Meta:
                def get(self, k):
                    return self._d.get(k)
            class _DB:
                def __init__(self):
                    self.state_meta = _Meta()
                    self.state_meta._d = {}
            db = _DB()
            db.state_meta._d["heartbeat:s1"] = StateCls(prompt="check inbox", interval_seconds=600, status="active", created_at=1000.0, last_fired_at=1000.0, fire_count=2).to_json()
            db.state_meta._d["heartbeat:s2"] = StateCls(prompt="old", interval_seconds=600, status="cleared", created_at=1000.0, last_fired_at=0.0, fire_count=0).to_json()
            mod._get_session_db = lambda: db
            a = mod.load_heartbeat("s1")
            b = mod.load_heartbeat("s2")
            c = mod.load_heartbeat("missing")
            d = mod.load_heartbeat("")
            return "%s:%s:%s:%s" % (a.prompt if a else "-", b is None, c is None, d is None)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
