"""twin for agent/transports/codex_app_server_session.py:_issue_interrupt."""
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
    PY_FN = "_issue_interrupt"
    C_FN = "_issue_interrupt"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Session = vars(mod).get("CodexAppServerSession")
            obj = object.__new__(Session)
            calls = []
            class _Client:
                def request(self, method, params, timeout=None):
                    calls.append((method, dict(params)))
                    return {}
            obj._client = _Client()
            obj._thread_id = "t1"
            obj._issue_interrupt("turn-9")
            obj._client = None
            obj._issue_interrupt("turn-9")
            return "%s:%s:%s" % (len(calls), calls[0][0] if calls else "-", calls[0][1].get("turnId") if calls else "-")
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
