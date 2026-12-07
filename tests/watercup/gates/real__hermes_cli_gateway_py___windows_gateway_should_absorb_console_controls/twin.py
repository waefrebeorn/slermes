"""twin for hermes_cli/gateway.py:_windows_gateway_should_absorb_console_controls."""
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
    PY_FN = "_windows_gateway_should_absorb_console_controls"
    C_FN = "_windows_gateway_should_absorb_console_controls"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = (mod.is_windows, mod._gateway_detached_env, mod._stdin_is_tty)
        try:
            mod.is_windows = lambda: bool(fx.get("is_windows"))
            mod._gateway_detached_env = lambda: bool(fx.get("detached_env"))
            mod._stdin_is_tty = lambda: bool(fx.get("stdin_tty"))
            return "1" if self._fn() else "0"
        finally:
            mod.is_windows, mod._gateway_detached_env, mod._stdin_is_tty = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
