"""twin for agent/transports/codex_app_server_session.py:ensure_started."""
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
    PY_FN = "ensure_started"
    C_FN = "ensure_started"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Session = vars(mod).get("CodexAppServerSession")
            obj = object.__new__(Session)
            class _Client:
                def __init__(self):
                    self.init_kw = None
                    self.calls = []
                def initialize(self, **kw):
                    self.init_kw = kw
                def request(self, method, params, timeout=None):
                    self.calls.append((method, dict(params)))
                    return {"thread": {"id": "thread-xyz"}}
            client = _Client()
            obj._thread_id = None
            obj._client = client
            obj._client_factory = lambda **kw: client
            obj._codex_bin = "codex"
            obj._codex_home = None
            obj._resume_thread_id = None
            obj._model = None
            obj._model_provider = None
            obj._developer_instructions = None
            obj._history_seed = None
            obj._cwd = "/tmp"
            obj._permission_profile = "workspace-write"
            obj._service_tier_sent = None
            tid = obj.ensure_started()
            tid2 = obj.ensure_started()
            return "%s:%s:%s:%s" % (tid, tid == tid2, len(client.calls), client.init_kw.get("client_name") if client.init_kw else "-")
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
