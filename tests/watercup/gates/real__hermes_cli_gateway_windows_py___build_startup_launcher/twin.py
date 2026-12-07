"""twin for hermes_cli/gateway_windows.py:_build_startup_launcher."""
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
    PY_FN = "_build_startup_launcher"
    C_FN = "_build_startup_launcher"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        s = self._fn(Path(fx.get("script_path") or "/h/gateway.cmd"))
        lines = [ln for ln in s.splitlines() if ln.strip()]
        return "%d|%s" % (len(lines), (lines[3] if len(lines) > 3 else "").replace("\\", "/"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
