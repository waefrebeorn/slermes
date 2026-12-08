"""twin for hermes_cli/heartbeat.py:due_prompt."""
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
    PY_FN = "due_prompt"
    C_FN = "hb_manager_due_prompt"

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
            out = mgr.due_prompt(now=2000.0)
            out2 = mgr.due_prompt(now=2000.0)
            return "%s:%d:%s:%s:%s" % (out.startswith("[Heartbeat "), st.fire_count, st.last_fired_at, states["s1"] is st, out2 is None)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
