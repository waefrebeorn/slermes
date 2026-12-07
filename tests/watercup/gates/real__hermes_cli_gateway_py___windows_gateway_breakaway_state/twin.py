"""twin for hermes_cli/gateway.py:_windows_gateway_breakaway_state."""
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
    PY_FN = "_windows_gateway_breakaway_state"
    C_FN = "_windows_gateway_breakaway_state"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os
        stub = types.ModuleType("hermes_cli._subprocess_compat")
        stub._WINDOWS_GATEWAY_BREAKAWAY_ENV = "GW_BREAKAWAY_FIXTURE"
        saved_mod = sys.modules.get("hermes_cli._subprocess_compat")
        saved_win = mod.is_windows
        saved_env = _os.environ.pop("GW_BREAKAWAY_FIXTURE", None)
        try:
            sys.modules["hermes_cli._subprocess_compat"] = stub
            mod.is_windows = lambda: bool(fx.get("is_windows"))
            if fx.get("env_value") is not None:
                _os.environ["GW_BREAKAWAY_FIXTURE"] = fx.get("env_value")
            r = self._fn()
            return "none" if r is None else str(r)
        finally:
            if saved_mod is None:
                sys.modules.pop("hermes_cli._subprocess_compat", None)
            else:
                sys.modules["hermes_cli._subprocess_compat"] = saved_mod
            mod.is_windows = saved_win
            _os.environ.pop("GW_BREAKAWAY_FIXTURE", None)
            if saved_env is not None:
                _os.environ["GW_BREAKAWAY_FIXTURE"] = saved_env

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
