"""twin for agent/transports/codex_app_server_session.py:_handle_server_request."""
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
    PY_FN = "_handle_server_request"
    C_FN = "_handle_server_request"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Session = vars(mod).get("CodexAppServerSession")
            obj = object.__new__(Session)
            obj._cwd = "/tmp"
            obj._routing = types.SimpleNamespace(auto_approve_exec=True, auto_approve_apply_patch=False)
            obj._approval_callback = None
            calls = []
            class _Client:
                def respond(self, rid, payload):
                    calls.append(("respond", rid, payload))
                def respond_error(self, rid, code=None, message=""):
                    calls.append(("respond_error", rid, code, message))
            obj._client = _Client()
            obj._handle_server_request({"id": 9, "method": "item/commandExecution/requestApproval", "params": {"command": "ls"}})
            obj._handle_server_request({"id": 10, "method": "bogus/method", "params": {}})
            return "%s:%s:%s" % (calls[0][2].get("decision"), calls[1][0], calls[1][2])
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
