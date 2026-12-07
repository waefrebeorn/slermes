"""twin for hermes_cli/gateway.py:_guard_supervised_gateway_conflict."""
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
    PY_FN = "_guard_supervised_gateway_conflict"
    C_FN = "_guard_supervised_gateway_conflict"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        lines = []
        saved_sup = mod._running_under_gateway_supervisor
        saved_inst = mod._is_service_installed
        saved_snap = mod.get_gateway_runtime_snapshot
        saved_err = mod.print_error
        try:
            mod._running_under_gateway_supervisor = lambda: bool(fx.get("supervising"))
            mod._is_service_installed = lambda: bool(fx.get("installed_probe"))
            mod.get_gateway_runtime_snapshot = lambda: types.SimpleNamespace(manager=fx.get("manager") or "systemd (user)", service_installed=bool(fx.get("snap_installed")), service_running=bool(fx.get("snap_running")))
            mod.print_error = lambda msg: lines.append(str(msg))
            try:
                self._fn(force=bool(fx.get("force")))
                return "ok"
            except SystemExit as e:
                return "exit:%s|%s" % (e.code, lines[0] if lines else "")
        finally:
            mod._running_under_gateway_supervisor = saved_sup
            mod._is_service_installed = saved_inst
            mod.get_gateway_runtime_snapshot = saved_snap
            mod.print_error = saved_err

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
