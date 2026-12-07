"""twin for hermes_cli/gateway_windows.py:_exec_schtasks."""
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
    PY_FN = "_exec_schtasks"
    C_FN = "_exec_schtasks"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_which = getattr(mod.shutil, "which", None) if hasattr(mod, "shutil") else None
        saved_run = getattr(mod.subprocess, "run", None) if hasattr(mod, "subprocess") else None
        class _Done:
            returncode = 0
            stdout = b"out-text"
            stderr = ""
        try:
            if saved_which is not None:
                mod.shutil.which = lambda name: "/win/schtasks.exe"
            if saved_run is not None:
                mod.subprocess.run = lambda *a, **kw: _Done()
            code, out, err = self._fn(["/Query"])
            return "%d|%s" % (code, out.strip())
        finally:
            if saved_which is not None:
                mod.shutil.which = saved_which
            if saved_run is not None:
                mod.subprocess.run = saved_run

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
