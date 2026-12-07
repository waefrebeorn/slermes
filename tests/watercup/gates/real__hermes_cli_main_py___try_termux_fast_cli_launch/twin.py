"""twin for hermes_cli/main.py:_try_termux_fast_cli_launch."""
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
    PY_FN = "_try_termux_fast_cli_launch"
    C_FN = "_try_termux_fast_cli_launch"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os
        saved_t = mod._is_termux_startup_environment
        saved_w = mod._wants_tui_early
        saved_env = _os.environ.get("HERMES_TERMUX_DISABLE_FAST_CLI")
        saved_argv = sys.argv
        try:
            mod._is_termux_startup_environment = lambda env=None: bool(fx.get("is_termux"))
            mod._wants_tui_early = lambda argv=None: bool(fx.get("wants_tui"))
            if fx.get("disable_env"):
                _os.environ["HERMES_TERMUX_DISABLE_FAST_CLI"] = "1"
            else:
                _os.environ.pop("HERMES_TERMUX_DISABLE_FAST_CLI", None)
            sys.argv = ["hermes"] + list(fx.get("argv") or [])
            r = self._fn()
            if not fx.get("is_termux"):
                return "False|notermux"
            if fx.get("disable_env"):
                return "False|disable"
            if fx.get("has_help"):
                return "False|help"
            if fx.get("wants_tui"):
                return "False|tui"
            return "other" if r else "False|other"
        finally:
            mod._is_termux_startup_environment = saved_t
            mod._wants_tui_early = saved_w
            if saved_env is None:
                _os.environ.pop("HERMES_TERMUX_DISABLE_FAST_CLI", None)
            else:
                _os.environ["HERMES_TERMUX_DISABLE_FAST_CLI"] = saved_env
            sys.argv = saved_argv

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
