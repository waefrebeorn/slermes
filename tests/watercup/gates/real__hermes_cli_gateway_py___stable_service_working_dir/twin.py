"""twin for hermes_cli/gateway.py:_stable_service_working_dir."""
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
    PY_FN = "_stable_service_working_dir"
    C_FN = "_stable_service_working_dir"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        saved_home = mod.get_hermes_home
        saved_root = getattr(mod, "PROJECT_ROOT", None)
        td = None
        try:
            if fx.get("home_is_dir"):
                td = tempfile.mkdtemp()
                mod.get_hermes_home = lambda: td
            else:
                mod.get_hermes_home = lambda: fx.get("home")
            if saved_root is not None:
                mod.PROJECT_ROOT = Path(fx.get("project_root") or "/proj/root")
            r = self._fn()
            return ("HOME" if td is not None else str(r)).replace("\\", "/")
        finally:
            mod.get_hermes_home = saved_home
            if saved_root is not None:
                mod.PROJECT_ROOT = saved_root

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
