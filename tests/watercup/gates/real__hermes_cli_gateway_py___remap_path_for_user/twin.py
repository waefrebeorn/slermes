"""twin for hermes_cli/gateway.py:_remap_path_for_user."""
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
    PY_FN = "_remap_path_for_user"
    C_FN = "_remap_path_for_user"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import os as _os
        saved = {k: _os.environ.get(k) for k in ("USERPROFILE", "HOME")}
        try:
            _os.environ["USERPROFILE"] = "/home/cur"
            _os.environ["HOME"] = "/home/cur"
            r = self._fn(fx.get("path") or "", fx.get("target_home") or "")
            return str(r).replace("\\", "/")
        finally:
            for k, v in saved.items():
                if v is None:
                    _os.environ.pop(k, None)
                else:
                    _os.environ[k] = v

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
