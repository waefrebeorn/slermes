"""twin for agent/transports/codex_app_server_session.py:close."""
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
    PY_FN = "close"
    C_FN = "close"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Session = vars(mod).get("CodexAppServerSession")
            obj = object.__new__(Session)
            import threading as _th
            class _Client:
                def __init__(self):
                    self.closed = 0
                def close(self):
                    self.closed += 1
            obj._closed = False
            obj._active_turn_lock = _th.Lock()
            obj._active_turn_id = "turn-1"
            obj._client = _Client()
            obj._thread_id = "t1"
            client = obj._client
            obj.close()
            obj.close()
            return "%s:%d:%s:%s" % (obj._closed, client.closed, obj._client is None, obj._thread_id is None)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
