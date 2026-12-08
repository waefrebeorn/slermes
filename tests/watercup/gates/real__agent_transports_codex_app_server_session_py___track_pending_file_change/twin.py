"""twin for agent/transports/codex_app_server_session.py:_track_pending_file_change."""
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
    PY_FN = "_track_pending_file_change"
    C_FN = "_track_pending_file_change"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Session = vars(mod).get("CodexAppServerSession")
            obj = object.__new__(Session)
            obj._pending_file_changes = {}
            started = {"method": "item/started", "params": {"item": {"id": "fc1", "type": "fileChange", "changes": [{"kind": {"type": "add"}, "path": "a.py"}, {"kind": {"type": "update"}, "path": "b.py"}]}}}
            obj._track_pending_file_change(started)
            stored = obj._pending_file_changes.get("fc1")
            completed = {"method": "item/completed", "params": {"item": {"id": "fc1", "type": "fileChange"}}}
            obj._track_pending_file_change(completed)
            return "%s:%d" % (stored, len(obj._pending_file_changes))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
