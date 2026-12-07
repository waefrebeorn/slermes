"""twin for hermes_cli/gateway_windows.py:_gateway_pids."""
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
    PY_FN = "_gateway_pids"
    C_FN = "_gateway_pids"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.gateway")
        stub.find_gateway_pids = lambda *a, **kw: list(fx.get("pids") or [])
        saved_gw = sys.modules.get("hermes_cli.gateway")
        try:
            sys.modules["hermes_cli.gateway"] = stub
            return ",".join(str(x) for x in self._fn())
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
