"""twin for hermes_cli/main.py:_termux_should_prefetch_update_check."""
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
    PY_FN = "_termux_should_prefetch_update_check"
    C_FN = "_termux_should_prefetch_update_check"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os
        saved_t = mod._is_termux_startup_environment
        saved_env = _os.environ.get("HERMES_TERMUX_PREFETCH_UPDATES")
        try:
            mod._is_termux_startup_environment = lambda env=None: bool(fx.get("is_termux"))
            if fx.get("prefetch_env"):
                _os.environ["HERMES_TERMUX_PREFETCH_UPDATES"] = "1"
            else:
                _os.environ.pop("HERMES_TERMUX_PREFETCH_UPDATES", None)
            return "1" if self._fn() else "0"
        finally:
            mod._is_termux_startup_environment = saved_t
            if saved_env is None:
                _os.environ.pop("HERMES_TERMUX_PREFETCH_UPDATES", None)
            else:
                _os.environ["HERMES_TERMUX_PREFETCH_UPDATES"] = saved_env

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
