"""twin for hermes_cli/auth.py:_auth_lock_holder_for."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "_auth_lock_holder_for"
    C_FN = "_auth_lock_holder_for"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(Path(fx.get("path") or "/tmp/auth.json"))
        return "local" if "local" in type(r).__name__ else "other"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
