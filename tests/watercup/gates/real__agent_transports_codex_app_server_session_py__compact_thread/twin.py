"""twin for agent/transports/codex_app_server_session.py:compact_thread."""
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
    PY_FN = "compact_thread"
    C_FN = "compact_thread"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Session = vars(mod).get("CodexAppServerSession")
            obj = object.__new__(Session)
            import threading as _th
            notes = [
                {"method": "turn/started", "params": {"threadId": "t1", "turn": {"id": "turn-c1"}}},
                {"method": "turn/completed", "params": {"threadId": "t1", "turn": {"id": "turn-c1", "status": "completed"}}},
            ]
            class _Client:
                def __init__(self):
                    self.calls = []
                    self.notes = list(notes)
                def request(self, method, params, timeout=None):
                    self.calls.append(method)
                    return {}
                def is_alive(self):
                    return True
                def take_server_request(self, timeout=0):
                    return None
                def take_notification(self, timeout=0):
                    return self.notes.pop(0) if self.notes else None
            obj._thread_id = "t1"
            obj._client = _Client()
            obj._interrupt_event = _th.Event()
            obj._active_turn_lock = _th.Lock()
            obj._active_turn_id = None
            obj._closed = False
            obj._on_event = None
            obj._pending_file_changes = {}
            result = obj.compact_thread(turn_timeout=5.0, notification_poll_timeout=0.01)
            return "%s:%s:%s:%s" % (result.turn_id, result.error is None, obj._client.calls, result.interrupted)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
