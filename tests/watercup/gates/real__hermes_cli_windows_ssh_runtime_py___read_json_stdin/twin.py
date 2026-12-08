"""twin for hermes_cli/windows_ssh_runtime.py:_read_json_stdin."""
import io
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/windows_ssh_runtime.py"
    PY_FN = "_read_json_stdin"
    C_FN = "_read_json_stdin"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _saved_stdin = sys.stdin
        try:
            sys.stdin = io.StringIO(fx.get("stdin") or "")
            try:
                r = self._fn()
                return "None" if r is None else "value:%s" % type(r).__name__
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            sys.stdin = _saved_stdin

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
