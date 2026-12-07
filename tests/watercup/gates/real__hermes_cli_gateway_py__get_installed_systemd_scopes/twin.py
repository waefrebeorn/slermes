"""twin for hermes_cli/gateway.py:get_installed_systemd_scopes."""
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
    PY_FN = "get_installed_systemd_scopes"
    C_FN = "get_installed_systemd_scopes"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        td = Path(tempfile.mkdtemp())
        user_p = td / "shared.service"
        sys_p = user_p if fx.get("same_path") else td / "sys.service"
        if fx.get("user_exists"):
            user_p.write_text("x")
        if fx.get("system_exists") and not fx.get("same_path"):
            sys_p.write_text("x")
        saved = mod.get_systemd_unit_path
        try:
            mod.get_systemd_unit_path = lambda system=False: sys_p if system else user_p
            return ",".join(self._fn())
        finally:
            mod.get_systemd_unit_path = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
