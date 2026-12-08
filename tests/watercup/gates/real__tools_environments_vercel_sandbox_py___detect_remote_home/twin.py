"""twin for tools/environments/vercel_sandbox.py:_detect_remote_home."""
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
    PY_FN = "_detect_remote_home"
    C_FN = "_detect_remote_home"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Env = vars(mod).get("VercelSandboxEnvironment")
            obj = object.__new__(Env)
            class _Res:
                def output(self):
                    return "/home/sandbox"
                exit_code = 0
            class _SB:
                def run_command(self, *a, **k):
                    return _Res()
            obj._sandbox = _SB()
            obj._workspace_root = "/vercel/sandbox"
            obj._task_id = "t1"
            return obj._detect_remote_home()
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
