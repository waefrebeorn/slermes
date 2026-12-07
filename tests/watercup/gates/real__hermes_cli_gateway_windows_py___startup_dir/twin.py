"""twin for hermes_cli/gateway_windows.py:_startup_dir."""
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
    PY_FN = "_startup_dir"
    C_FN = "_startup_dir"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import os as _os, tempfile as _tf
        td = Path(_tf.mkdtemp())
        saved = _os.environ.get("APPDATA")
        try:
            _os.environ["APPDATA"] = str(td)
            r = self._fn()
            return str(r).replace("\\", "/").replace(str(td).replace("\\", "/"), "TD")
        finally:
            if saved is None:
                _os.environ.pop("APPDATA", None)
            else:
                _os.environ["APPDATA"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
