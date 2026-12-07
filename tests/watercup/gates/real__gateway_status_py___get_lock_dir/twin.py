"""twin for gateway/status.py:_get_lock_dir."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/status.py"
    PY_FN = "_get_lock_dir"
    C_FN = "_get_lock_dir"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os
        saved = {k: _os.environ.get(k) for k in ("HERMES_GATEWAY_LOCK_DIR", "XDG_STATE_HOME", "HOME", "USERPROFILE")}
        try:
            for k in saved:
                _os.environ.pop(k, None)
            if fx.get("override"):
                _os.environ["HERMES_GATEWAY_LOCK_DIR"] = fx.get("override")
            if fx.get("xdg_state_home") is not None:
                _os.environ["XDG_STATE_HOME"] = fx.get("xdg_state_home")
            _os.environ["HOME"] = fx.get("home") or "/home/u"
            _os.environ["USERPROFILE"] = fx.get("home") or "/home/u"
            r = self._fn()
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
