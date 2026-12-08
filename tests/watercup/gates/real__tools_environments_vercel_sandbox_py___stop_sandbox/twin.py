"""twin for tools/environments/vercel_sandbox.py:_stop_sandbox."""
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
    PY_FN = "_stop_sandbox"
    C_FN = "_stop_sandbox"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            class _NewSB:
                def __init__(self):
                    self.calls = []
                def stop(self, *a, **k):
                    self.calls.append((a, k))
            class _OldSB:
                def __init__(self):
                    self.calls = 0
                def stop(self):
                    self.calls += 1
            Env = vars(mod).get("VercelSandboxEnvironment")
            new = _NewSB()
            Env._stop_sandbox(new)
            old = _OldSB()
            Env._stop_sandbox(old)
            r = Env._stop_sandbox(None)
            return "%s:%s:%s:%s" % (len(new.calls), new.calls[0][1].get("blocking"), old.calls, r is None)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
