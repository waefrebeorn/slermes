"""twin for tools/mcp/oauth.py:_make_callback_handler."""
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
    PY_FN = "_make_callback_handler"
    C_FN = "_make_callback_handler"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn()
        return "count:%d" % len(r[1]) if isinstance(r, tuple) and isinstance(r[1], dict) else str(type(r).__name__)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
