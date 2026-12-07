"""twin for hermes_cli/gateway.py:_hermes_home_for_target_user."""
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
    PY_FN = "_hermes_home_for_target_user"
    C_FN = "_hermes_home_for_target_user"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import os as _os
        saved = {k: _os.environ.get(k) for k in ("HERMES_HOME", "USERPROFILE", "HOME")}
        try:
            _os.environ["HERMES_HOME"] = fx.get("hermes_home") or ""
            _os.environ["USERPROFILE"] = "/home/cur"
            _os.environ["HOME"] = "/home/cur"
            r = self._fn(fx.get("target_home_dir") or "")
            return str(r).replace("\\", "/")
        finally:
            for k in saved:
                _os.environ.pop(k, None)
            for k, v in saved.items():
                if v is not None:
                    _os.environ[k] = v

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
