"""twin for gateway/run.py:_planned_restart_notification_path."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_planned_restart_notification_path"
    C_FN = "gw_planned_restart_path_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._hermes_home
        try:
            mod._hermes_home = Path(fx.get("home") or "")
            return str(self._fn()).replace("\\", "/")
        finally:
            mod._hermes_home = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
