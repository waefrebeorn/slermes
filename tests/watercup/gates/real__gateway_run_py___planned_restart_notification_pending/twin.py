"""twin for gateway/run.py:_planned_restart_notification_pending."""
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
    PY_FN = "_planned_restart_notification_pending"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._hermes_home
        home = Path(fx.get("home") or "home")
        home.mkdir(parents=True, exist_ok=True)
        try:
            if fx.get("marker"):
                (home / ".restart_pending.json").write_text("{}", encoding="utf-8")
            else:
                (home / ".restart_pending.json").unlink(missing_ok=True)
            mod._hermes_home = home
            return "1" if self._fn() else "0"
        finally:
            mod._hermes_home = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
