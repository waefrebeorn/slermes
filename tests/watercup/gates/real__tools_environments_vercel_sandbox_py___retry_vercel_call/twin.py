"""twin for tools/environments/vercel_sandbox.py:_retry_vercel_call."""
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
    PY_FN = "_retry_vercel_call"
    C_FN = "_retry_vercel_call"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            class _E503(Exception):
                status_code = 503
            calls = {"n": 0}
            def _flaky():
                calls["n"] += 1
                if calls["n"] < 2:
                    raise _E503("busy")
                return "ok"
            r = mod._retry_vercel_call("probe", _flaky, attempts=3)
            calls2 = {"n": 0}
            def _bad():
                calls2["n"] += 1
                raise ValueError("nope")
            err = "none"
            try:
                mod._retry_vercel_call("probe", _bad, attempts=3)
            except ValueError:
                err = "ValueError"
            return "%s:%d:%s:%d" % (r, calls["n"], err, calls2["n"])
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
