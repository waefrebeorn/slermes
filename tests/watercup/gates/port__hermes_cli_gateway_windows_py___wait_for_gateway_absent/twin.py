"""twin for hermes_cli/gateway_windows.py:_wait_for_gateway_absent."""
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
    PY_FN = "_wait_for_gateway_absent"
    C_FN = "_wait_for_gateway_absent"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        status_stub = types.ModuleType("gateway.status")
        status_stub.get_running_pid = lambda *a, **kw: None
        saved_status = sys.modules.get("gateway.status")
        saved_pids = getattr(mod, "_gateway_pids", None)
        try:
            sys.modules["gateway.status"] = status_stub
            if saved_pids is not None:
                mod._gateway_pids = lambda: []
            r = self._fn(timeout_s=0.2, interval_s=0.01)
            return str(r)
        finally:
            if saved_status is None:
                sys.modules.pop("gateway.status", None)
            else:
                sys.modules["gateway.status"] = saved_status
            if saved_pids is not None:
                mod._gateway_pids = saved_pids

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
