"""twin for hermes_cli/gateway_windows.py:_build_scheduled_task_xml."""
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
    PY_FN = "_build_scheduled_task_xml"
    C_FN = "_build_scheduled_task_xml"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        s = self._fn(fx.get("task_name") or "HermesGateway", Path(fx.get("launcher_path") or "/h/gateway.vbs"), fx.get("user"))
        return "hasuser" if "<UserId>" in s else "nouser"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
