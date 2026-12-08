"""twin for agent/transports/codex_app_server_session.py:_decide_exec_approval."""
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
    PY_MODULE = "agent/transports/codex_app_server_session.py"
    PY_FN = "_decide_exec_approval"
    C_FN = "_decide_exec_approval"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Session = vars(mod).get("CodexAppServerSession")
            obj = object.__new__(Session)
            obj._cwd = "/default-cwd"
            obj._routing = types.SimpleNamespace(auto_approve_exec=True, auto_approve_apply_patch=False)
            obj._approval_callback = None
            a = obj._decide_exec_approval({"command": "ls -la", "cwd": "/tmp/x"})
            seen = []
            def _cb(cmd, desc, allow_permanent=False):
                seen.append((cmd, desc))
                return "once"
            obj._routing = types.SimpleNamespace(auto_approve_exec=False, auto_approve_apply_patch=False)
            obj._approval_callback = _cb
            b = obj._decide_exec_approval({"command": "ls -la", "cwd": "/tmp/x", "reason": "why"})
            return "%s:%s:%s:%s" % (a, b, seen[0][0] if seen else "-", "why" in seen[0][1] if seen else False)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
