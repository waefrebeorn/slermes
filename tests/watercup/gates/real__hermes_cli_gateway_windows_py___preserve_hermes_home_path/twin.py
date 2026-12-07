"""twin for hermes_cli/gateway_windows.py:_preserve_hermes_home_path."""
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
    PY_FN = "_preserve_hermes_home_path"
    C_FN = "_preserve_hermes_home_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        home = td / "home"
        home.mkdir()
        mod = self._mod
        saved_home = getattr(mod, "_hermes_home", None)
        try:
            if saved_home is not None:
                mod._hermes_home = lambda: home
            r = self._fn(str(home / "gateway-service" / "x.cmd"))
            return str(r).replace("\\", "/").replace(str(td).replace("\\", "/"), "TD")
        finally:
            if saved_home is not None:
                mod._hermes_home = saved_home

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
