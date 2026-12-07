"""twin for hermes_cli/gateway_windows.py:_should_fall_back."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway_windows.py"
    PY_FN = "_should_fall_back"
    C_FN = "_should_fall_back"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(int(fx.get("code") or 0), fx.get("detail") or ""))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
