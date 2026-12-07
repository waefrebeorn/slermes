"""twin for hermes_cli/gateway_windows.py:query_task_status."""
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
    PY_FN = "query_task_status"
    C_FN = "query_task_status"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_exec = getattr(mod, "_exec_schtasks", None)
        saved_name = getattr(mod, "get_task_name", None)
        try:
            if saved_exec is not None:
                mod._exec_schtasks = lambda args: (int(fx.get("code") or 0), fx.get("out") or "", "")
            if saved_name is not None:
                mod.get_task_name = lambda: "HermesGateway"
            info = self._fn()
            return ",".join("%s=%s" % (k, info[k]) for k in sorted(info))
        finally:
            if saved_exec is not None:
                mod._exec_schtasks = saved_exec
            if saved_name is not None:
                mod.get_task_name = saved_name

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
