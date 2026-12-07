"""twin for hermes_cli/gateway_windows.py:windowless_gateway_restart_spec."""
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
    PY_FN = "windowless_gateway_restart_spec"
    C_FN = "windowless_gateway_restart_spec"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        argv, cwd, env = self._fn(list(fx.get("run_argv") or []))
        return "None|%s|%d" % (cwd, len(env)) if argv is not None else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
