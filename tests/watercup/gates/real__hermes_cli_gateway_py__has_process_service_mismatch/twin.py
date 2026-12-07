"""twin for hermes_cli/gateway.py:has_process_service_mismatch."""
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
    PY_FN = "has_process_service_mismatch"
    C_FN = "has_process_service_mismatch"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        snap = mod.GatewayRuntimeSnapshot(manager="systemd", service_installed=bool(fx.get("service_installed")), service_running=bool(fx.get("service_running")), gateway_pids=tuple(range(int(fx.get("npids") or 0))), service_scope=None)
        return "1" if snap.has_process_service_mismatch else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
