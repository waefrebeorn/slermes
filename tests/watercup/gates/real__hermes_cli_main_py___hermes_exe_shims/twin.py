"""twin for hermes_cli/main.py:_hermes_exe_shims."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main.py"
    PY_FN = "_hermes_exe_shims"
    C_FN = "_hermes_exe_shims"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_cli.main_install_repair as _mir
        saved_win = getattr(_mir, "_is_windows", None)
        saved_names = getattr(_mir, "_load_console_script_names", None)
        try:
            if saved_win is not None:
                _mir._is_windows = lambda: bool(fx.get("is_windows"))
            if saved_names is not None:
                _mir._load_console_script_names = lambda: set(fx.get("names") or []) if fx.get("names") is not None else set()
            r = self._fn(Path("/scripts"))
            return ",".join(p.name.replace(".exe", "") for p in r) if r else "none"
        finally:
            if saved_win is not None:
                _mir._is_windows = saved_win
            if saved_names is not None:
                _mir._load_console_script_names = saved_names

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
