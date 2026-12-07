"""twin for hermes_cli/gateway_windows.py:get_task_name."""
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
    PY_FN = "get_task_name"
    C_FN = "get_task_name"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.gateway")
        stub._profile_suffix = lambda: fx.get("suffix") or ""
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
