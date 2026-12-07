"""twin for agent/anthropic_credentials.py:_write_claude_code_credentials."""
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
    PY_MODULE = "agent/anthropic_credentials.py"
    PY_FN = "_write_claude_code_credentials"
    C_FN = "_write_claude_code_credentials"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _td = tempfile.mkdtemp()
        _target = Path(_td) / ".credentials.json"
        mod = self._mod
        saved = getattr(mod, "claude_code_credentials_path", None)
        try:
            if saved is not None:
                mod.claude_code_credentials_path = lambda: _target
            try:
                r = self._fn("at", "rt", 0)
                return "returned" if r is None else "value"
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved is not None:
                mod.claude_code_credentials_path = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
