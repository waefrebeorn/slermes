"""twin for hermes_cli/gateway_windows.py:_assert_windows."""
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
    PY_FN = "_assert_windows"
    C_FN = "_assert_windows"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved_platform = sys.platform
        try:
            sys.platform = "win32" if fx.get("is_windows") else "linux"
            try:
                self._fn()
                return "ok"
            except RuntimeError:
                return "raise:RuntimeError"
        finally:
            sys.platform = saved_platform

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
