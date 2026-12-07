"""twin for hermes_cli/gateway_windows.py:_windows_stop_drain_timeout."""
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
    PY_FN = "_windows_stop_drain_timeout"
    C_FN = "_windows_stop_drain_timeout"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.gateway")
        stub._get_restart_drain_timeout = lambda: fx.get("configured")
        saved_gw = sys.modules.get("hermes_cli.gateway")
        try:
            sys.modules["hermes_cli.gateway"] = stub
            return str(self._fn())
        finally:
            if saved_gw is None:
                sys.modules.pop("hermes_cli.gateway", None)
            else:
                sys.modules["hermes_cli.gateway"] = saved_gw

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
