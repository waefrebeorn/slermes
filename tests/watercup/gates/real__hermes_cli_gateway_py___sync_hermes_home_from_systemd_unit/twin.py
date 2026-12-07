"""twin for hermes_cli/gateway.py:_sync_hermes_home_from_systemd_unit."""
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
    PY_FN = "_sync_hermes_home_from_systemd_unit"
    C_FN = "_sync_hermes_home_from_systemd_unit"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os
        saved_file = mod._hermes_home_from_systemd_unit_file
        saved_show = mod._systemctl_show
        saved_home = _os.environ.get("HERMES_HOME")
        try:
            mod._hermes_home_from_systemd_unit_file = lambda system=False: fx.get("unit_home")
            mod._systemctl_show = lambda props, system=False: {"Environment": "HERMES_HOME=" + (fx.get("show_home") or "")} if fx.get("show_home") else {}
            if fx.get("env_home") is not None:
                _os.environ["HERMES_HOME"] = fx.get("env_home")
            else:
                _os.environ.pop("HERMES_HOME", None)
            self._fn(bool(fx.get("system")))
            return _os.environ.get("HERMES_HOME", "")
        finally:
            mod._hermes_home_from_systemd_unit_file = saved_file
            mod._systemctl_show = saved_show
            if saved_home is None:
                _os.environ.pop("HERMES_HOME", None)
            else:
                _os.environ["HERMES_HOME"] = saved_home

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
