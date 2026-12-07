"""twin for hermes_cli/gateway_windows.py:_install_scheduled_task."""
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
    PY_FN = "_install_scheduled_task"
    C_FN = "_install_scheduled_task"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_exec = getattr(mod, "_exec_schtasks", None)
        try:
            if saved_exec is not None:
                mod._exec_schtasks = lambda args: (1, "", "ERROR: Access is denied.")
            ok, detail = self._fn(fx.get("task_name") or "HermesGateway", Path("/h/gateway.cmd"))
            return "%s|%s" % (ok, "denied" if "Access is denied" in detail else "other")
        finally:
            if saved_exec is not None:
                mod._exec_schtasks = saved_exec

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
