"""twin for hermes_cli/gateway_windows.py:_stable_gateway_working_dir."""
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
    PY_FN = "_stable_gateway_working_dir"
    C_FN = "_stable_gateway_working_dir"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        home = td / "home"
        home.mkdir()
        proj = td / "proj"
        proj.mkdir()
        r = self._fn(proj, home)
        return str(r).replace("\\", "/").replace(str(td).replace("\\", "/"), "TD")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
