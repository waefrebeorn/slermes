"""twin for agent/transports/codex_app_server_session.py:request_steer."""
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
    PY_FN = "request_steer"
    C_FN = "request_steer"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Session = vars(mod).get("CodexAppServerSession")
            obj = object.__new__(Session)
            import threading as _th
            class _Client:
                def __init__(self, resp):
                    self.resp = resp
                    self.calls = []
                def request(self, method, params, timeout=None):
                    self.calls.append((method, dict(params)))
                    return self.resp
            obj._active_turn_lock = _th.Lock()
            obj._active_turn_id = "turn-1"
            obj._thread_id = "t1"
            obj._client = _Client({"turnId": "turn-1"})
            a = obj.request_steer("  hi there ")
            input_text = obj._client.calls[0][1]["input"][0]["text"] if obj._client.calls else "-"
            obj._client = _Client({"turnId": "other"})
            b = obj.request_steer("hi")
            c = obj.request_steer("   ")
            return "%s:%s:%s:%s" % (a, input_text, b, c)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
