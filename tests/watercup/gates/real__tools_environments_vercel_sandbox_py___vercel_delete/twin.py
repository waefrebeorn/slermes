"""twin for tools/environments/vercel_sandbox.py:_vercel_delete."""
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
    PY_FN = "_vercel_delete"
    C_FN = "_vercel_delete"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Env = vars(mod).get("VercelSandboxEnvironment")
            obj = object.__new__(Env)
            class _Res:
                def output(self):
                    return ""
                exit_code = 0
            class _SB:
                def __init__(self):
                    self.scripts = []
                def run_command(self, *a, **k):
                    self.scripts.append(a)
                    return _Res()
            obj._sandbox = _SB()
            obj._workspace_root = "/vercel/sandbox"
            obj._vercel_delete(["/remote/a.txt"])
            obj._vercel_delete([])
            scripts = obj._sandbox.scripts
            joined = " ".join(str(s) for s in scripts)
            return "%s:%d" % (("rm" in joined and "a.txt" in joined), len(scripts))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
