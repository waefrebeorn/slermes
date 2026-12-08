"""twin for agent/transports/codex_app_server_session.py:_decide_apply_patch_approval."""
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
    PY_FN = "_decide_apply_patch_approval"
    C_FN = "_decide_apply_patch_approval"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Session = vars(mod).get("CodexAppServerSession")
            obj = object.__new__(Session)
            obj._cwd = "/default-cwd"
            obj._routing = types.SimpleNamespace(auto_approve_exec=False, auto_approve_apply_patch=True)
            obj._approval_callback = None
            obj._pending_file_changes = {"item-1": "1 add: a.py"}
            a = obj._decide_apply_patch_approval({"itemId": "item-1", "reason": "r", "grantRoot": "/repo"})
            seen = []
            def _cb(cmd, desc, allow_permanent=False):
                seen.append((cmd, desc))
                return "deny"
            obj._routing = types.SimpleNamespace(auto_approve_exec=False, auto_approve_apply_patch=False)
            obj._approval_callback = _cb
            b = obj._decide_apply_patch_approval({"itemId": "item-1", "reason": "r", "grantRoot": "/repo"})
            return "%s:%s:%s" % (a, b, "1 add" in seen[0][1] if seen else False)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
