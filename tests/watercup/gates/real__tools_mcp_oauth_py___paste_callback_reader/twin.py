"""twin for tools/mcp/oauth.py:_paste_callback_reader."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/oauth.py"
    PY_FN = "_paste_callback_reader"
    C_FN = "_paste_callback_reader"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved_stdin = sys.stdin
        result = {}
        try:
            sys.stdin = types.SimpleNamespace(readline=lambda: "")
            r = self._fn(result)
            return "returned" if r is None else "value"
        finally:
            sys.stdin = saved_stdin

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
