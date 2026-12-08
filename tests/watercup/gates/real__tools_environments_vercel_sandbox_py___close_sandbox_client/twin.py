"""twin for tools/environments/vercel_sandbox.py:_close_sandbox_client."""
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
    PY_FN = "_close_sandbox_client"
    C_FN = "_close_sandbox_client"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            class _Client:
                def __init__(self):
                    self.closed = False
                def close(self):
                    self.closed = True
            sb = types.SimpleNamespace(client=_Client())
            Env = vars(mod).get("VercelSandboxEnvironment")
            Env._close_sandbox_client(sb)
            r = Env._close_sandbox_client(None)
            return "%s:%s" % (sb.client.closed, r is None)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
