"""twin for agent/transports/codex_app_server.py:take_server_request."""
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
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/transports/codex_app_server.py"
    PY_FN = "take_server_request"
    C_FN = "take_server_request"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Client = vars(mod).get("CodexAppServerClient")
            if Client is None:
                return "noclass"
            class _FakeStdin:
                def __init__(self):
                    self.buf = []
                    self.closed = False
                def write(self, b):
                    self.buf.append(b)
                    return len(b)
                def flush(self):
                    pass
                def close(self):
                    self.closed = True
            class _FakeProc:
                def __init__(self):
                    self.pid = 4242
                    self.stdin = _FakeStdin()
                    self.stdout = None
                    self.stderr = None
                    self._rc = None
                def poll(self):
                    return self._rc
                def terminate(self):
                    self._rc = 0
                def wait(self, timeout=None):
                    self._rc = 0
                    return 0
            obj = object.__new__(Client)
            obj._proc = _FakeProc()
            obj._next_id = 1
            obj._pending = {}
            obj._pending_lock = threading.Lock()
            obj._notifications = queue.Queue()
            obj._server_requests = queue.Queue()
            obj._stderr_lines = []
            obj._stderr_lock = threading.Lock()
            obj._closed = False
            obj._initialized = False
            obj._server_requests.put({"id": 5, "method": "approve"})
            first = obj.take_server_request(timeout=0)
            second = obj.take_server_request(timeout=0)
            return "%s:%s:%d" % (first["method"], second is None, first["id"])
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
