"""twin for hermes_cli/gateway.py:_runtime_health_lines."""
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
    PY_FN = "_runtime_health_lines"
    C_FN = "_runtime_health_lines"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("gateway.status")
        stub.read_runtime_status = lambda: fx.get("state")
        stub.runtime_status_heartbeat_age_s = lambda s: fx.get("heartbeat_age")
        stub.runtime_status_is_stale = lambda s: bool(fx.get("is_stale"))
        stub.runtime_status_pid_is_live = lambda s: bool(fx.get("pid_live"))
        stub.parse_active_agents = lambda v: 0
        saved = sys.modules.get("gateway.status")
        try:
            sys.modules["gateway.status"] = stub
            r = self._fn()
            return "|".join(r)
        finally:
            if saved is None:
                sys.modules.pop("gateway.status", None)
            else:
                sys.modules["gateway.status"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
