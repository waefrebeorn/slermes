"""twin for agent/transports/codex_app_server.py:request."""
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
    PY_FN = "request"
    C_FN = "request"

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
            class _ReplyStdin:
                def __init__(self):
                    self.buf = []
                    self.closed = False
                    self.mode = "result"
                    self.ref = None
                def write(self, b):
                    self.buf.append(b)
                    req = json.loads(b.decode("utf-8"))
                    rid = req.get("id")
                    if self.mode == "result":
                        reply = {"id": rid, "result": {"echo": rid}}
                    else:
                        reply = {"id": rid, "error": {"code": -32601, "message": "no method"}}
                    pend = self.ref._pending.get(rid) if self.ref is not None else None
                    if pend is not None:
                        pend.put_nowait(reply)
                    return len(b)
                def flush(self):
                    pass
                def close(self):
                    self.closed = True
            stdin = _ReplyStdin()
            obj._proc.stdin = stdin
            stdin.ref = obj
            res = obj.request("initialize", {"a": 1}, timeout=5)
            stdin.mode = "error"
            errname = "none"
            errcode = 0
            try:
                obj.request("bogus/method", {}, timeout=5)
            except Exception as exc:
                errname = type(exc).__name__
                errcode = getattr(exc, "code", 0)
            return "%s:%s:%d" % (res["echo"], errname, errcode)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
