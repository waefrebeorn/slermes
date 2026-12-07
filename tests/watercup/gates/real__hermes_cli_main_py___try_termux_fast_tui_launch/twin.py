"""twin for hermes_cli/main.py:_try_termux_fast_tui_launch."""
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
    PY_FN = "_try_termux_fast_tui_launch"
    C_FN = "_try_termux_fast_tui_launch"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_t = mod._is_termux_startup_environment
        saved_w = mod._wants_tui_early
        saved_argv = sys.argv
        try:
            mod._is_termux_startup_environment = lambda env=None: bool(fx.get("is_termux"))
            mod._wants_tui_early = lambda argv=None: bool(fx.get("wants_tui"))
            sys.argv = ["hermes"] + list(fx.get("argv") or [])
            r = self._fn()
            if not fx.get("is_termux"):
                return "False|notermux"
            if fx.get("has_help"):
                return "False|help"
            if not fx.get("wants_tui"):
                return "False|notui"
            return "other" if r else "False|other"
        finally:
            mod._is_termux_startup_environment = saved_t
            mod._wants_tui_early = saved_w
            sys.argv = saved_argv

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
