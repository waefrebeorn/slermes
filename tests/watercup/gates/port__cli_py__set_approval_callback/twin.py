"""twin for cli.py:set_approval_callback."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "set_approval_callback"
    C_FN = "set_approval_callback"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        calls = []
        try:
            r = self._fn(lambda *a, **kw: calls.append(a))
            return "returned" if r is None else str(r)[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
