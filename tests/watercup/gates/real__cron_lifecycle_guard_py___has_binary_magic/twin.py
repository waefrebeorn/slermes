"""twin for cron/lifecycle_guard.py:_has_binary_magic."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cron/lifecycle_guard.py"
    PY_FN = "_has_binary_magic"
    C_FN = "_has_binary_magic"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn((fx.get("data") or "hello").encode()))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
