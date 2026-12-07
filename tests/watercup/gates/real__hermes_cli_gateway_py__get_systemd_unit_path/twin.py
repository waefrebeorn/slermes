"""twin for hermes_cli/gateway.py:get_systemd_unit_path."""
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
    PY_FN = "get_systemd_unit_path"
    C_FN = "get_systemd_unit_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_name = mod.get_service_name
        saved_dir = getattr(mod, "_SYSTEM_UNIT_DIR", None)
        saved_user = mod.user_systemd_unit_dir
        try:
            mod.get_service_name = lambda: "hermes-gateway"
            if saved_dir is not None:
                mod._SYSTEM_UNIT_DIR = Path("/etc/systemd/system")
            mod.user_systemd_unit_dir = lambda: Path("/user/unit")
            r = self._fn(bool(fx.get("system")))
            return str(r).replace("\\", "/")
        finally:
            mod.get_service_name = saved_name
            if saved_dir is not None:
                mod._SYSTEM_UNIT_DIR = saved_dir
            mod.user_systemd_unit_dir = saved_user

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
