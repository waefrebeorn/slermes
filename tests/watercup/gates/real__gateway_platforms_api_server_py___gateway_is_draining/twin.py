"""twin for gateway/platforms/api_server.py:_gateway_is_draining."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/api_server.py"
    PY_FN = "_gateway_is_draining"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        run_stub = types.ModuleType("gateway.run")
        run_stub._gateway_runner_ref = lambda: (object() if fx.get("runner_present") else None)
        fire_stub = types.ModuleType("gateway.platforms.api_server_fire_startup")
        fire_stub.runner_is_draining = lambda runner: bool(fx.get("draining"))
        saved = (sys.modules.get("gateway.run"), sys.modules.get("gateway.platforms.api_server_fire_startup"))
        try:
            sys.modules["gateway.run"] = run_stub
            sys.modules["gateway.platforms.api_server_fire_startup"] = fire_stub
            r = mod.APIServerAdapter._gateway_is_draining()
            return "1" if r else "0"
        finally:
            if saved[0] is None:
                sys.modules.pop("gateway.run", None)
            else:
                sys.modules["gateway.run"] = saved[0]
            if saved[1] is None:
                sys.modules.pop("gateway.platforms.api_server_fire_startup", None)
            else:
                sys.modules["gateway.platforms.api_server_fire_startup"] = saved[1]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
