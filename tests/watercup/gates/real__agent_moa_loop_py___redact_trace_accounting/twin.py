"""twin for agent/moa_loop.py:_redact_trace_accounting."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/moa_loop.py"
    PY_FN = "_redact_trace_accounting"
    C_FN = "_redact_trace_accounting"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("acct") or "not-acct"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
