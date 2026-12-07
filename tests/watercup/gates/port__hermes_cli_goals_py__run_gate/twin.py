"""twin for hermes_cli/goals.py:run_gate."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/goals.py"
    PY_FN = "run_gate"
    C_FN = "run_gate"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_run = getattr(mod.subprocess, "run", None) if hasattr(mod, "subprocess") else None
        gate = types.SimpleNamespace(command=fx.get("command") or "make test", timeout_seconds=5)
        class _Done:
            returncode = 0
            stdout = "out"
            stderr = ""
        try:
            if saved_run is not None:
                mod.subprocess.run = lambda *a, **kw: _Done()
            r = self._fn(gate)
            return "%s|%s|%s" % (r[0], r[1], r[2]) if isinstance(r, tuple) else str(r)
        finally:
            if saved_run is not None:
                mod.subprocess.run = saved_run

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
