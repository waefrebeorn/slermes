"""twin for tools/environments/vercel_sandbox.py:_vercel_bulk_upload."""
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
    PY_FN = "_vercel_bulk_upload"
    C_FN = "_vercel_bulk_upload"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Env = vars(mod).get("VercelSandboxEnvironment")
            obj = object.__new__(Env)
            class _SB:
                def __init__(self):
                    self.payloads = []
                def write_files(self, payload):
                    self.payloads.append(payload)
            obj._sandbox = _SB()
            d = Path(tempfile.mkdtemp(prefix="ve-up-"))
            host = d / "f.txt"
            host.write_bytes(b"hello")
            obj._vercel_bulk_upload([(str(host), "/remote/x.txt")])
            obj._vercel_bulk_upload([])
            p = obj._sandbox.payloads
            return "%s:%d:%d" % (p[0][0]["path"], len(p[0][0]["content"]), len(p))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
