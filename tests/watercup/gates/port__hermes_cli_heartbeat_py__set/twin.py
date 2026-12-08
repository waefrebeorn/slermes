"""twin for hermes_cli/heartbeat.py:set."""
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
    PY_FN = "set"
    C_FN = "hb_manager_set"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            StateCls = vars(mod).get("HeartbeatState")
            MgrCls = vars(mod).get("HeartbeatManager")
            states = {}
            def _load(sid):
                return states.get(sid)
            def _save(sid, state):
                if sid:
                    states[sid] = state
            mod.load_heartbeat = _load
            mod.save_heartbeat = _save
            st = StateCls(prompt="check inbox", interval_seconds=600, status="active", created_at=1000.0, last_fired_at=1000.0, fire_count=2)
            states["s1"] = st
            mgr = MgrCls("s1")
            mgr2 = MgrCls("s2")
            st2 = mgr2.set("  check inbox  ", 600)
            err = "none"
            try:
                mgr2.set("", 600)
            except ValueError:
                err = "ValueError"
            return "%s:%d:%s:%s:%s" % (st2.prompt, st2.interval_seconds, st2.status, states.get("s2") is st2, err)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
