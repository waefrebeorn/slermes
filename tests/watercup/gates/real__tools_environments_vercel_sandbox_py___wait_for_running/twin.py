"""twin for tools/environments/vercel_sandbox.py:_wait_for_running."""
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
    PY_MODULE = "tools/environments/vercel_sandbox.py"
    PY_FN = "_wait_for_running"
    C_FN = "_wait_for_running"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Env = vars(mod).get("VercelSandboxEnvironment")
            obj = object.__new__(Env)
            class _FakeStatus:
                RUNNING = "running"
                ABORTED = "aborted"
                FAILED = "failed"
                STOPPED = "stopped"
            mod._sandbox_status_type = lambda: _FakeStatus
            class _SB:
                def __init__(self, status):
                    self.status = status
                    self.waited = False
                def wait_for_status(self, running, timeout=None, poll_interval=None):
                    self.waited = True
                    self.status = running
            obj._sandbox = _SB("running")
            a = obj._wait_for_running()
            obj._sandbox = _SB("failed")
            err = "none"
            try:
                obj._wait_for_running()
            except RuntimeError as exc:
                err = "RuntimeError:" + str(exc).split(":")[0]
            obj._sandbox = _SB("starting")
            obj._wait_for_running()
            waited = obj._sandbox.waited
            return "%s:%s:%s" % (a is None, err, waited)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
