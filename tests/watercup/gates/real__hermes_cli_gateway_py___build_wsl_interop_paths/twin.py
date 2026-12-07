"""twin for hermes_cli/gateway.py:_build_wsl_interop_paths."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_build_wsl_interop_paths"
    C_FN = "_build_wsl_interop_paths"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import shutil as _sh
        saved_wsl = mod.is_wsl
        saved_which = _sh.which
        try:
            mod.is_wsl = lambda: bool(fx.get("is_wsl"))
            _sh.which = lambda name: "/mnt/c/WINDOWS/System32/" + name if name == "powershell.exe" else None
            r = self._fn(list(fx.get("path_entries") or []))
            return ",".join(str(p).replace("\\", "/") for p in r)
        finally:
            mod.is_wsl = saved_wsl
            _sh.which = saved_which

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
