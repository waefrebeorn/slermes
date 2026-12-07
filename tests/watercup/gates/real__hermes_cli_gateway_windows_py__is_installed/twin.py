"""twin for hermes_cli/gateway_windows.py:is_installed."""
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
    PY_FN = "is_installed"
    C_FN = "is_installed"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {k: getattr(mod, k, None) for k in ("is_task_registered", "is_startup_entry_installed")}
        try:
            if saved.get("is_task_registered") is not None:
                mod.is_task_registered = lambda: bool(fx.get("task_registered"))
            if saved.get("is_startup_entry_installed") is not None:
                mod.is_startup_entry_installed = lambda: bool(fx.get("startup"))
            return str(self._fn())
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
