"""twin for hermes_cli/gateway.py:_ensure_user_systemd_env."""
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
    PY_FN = "_ensure_user_systemd_env"
    C_FN = "_ensure_user_systemd_env"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os
        saved_getuid = getattr(_os, "getuid", None)
        saved_ours = mod._runtime_dir_is_ours
        saved_exists = mod._path_exists_safe
        saved_env = {k: _os.environ.get(k) for k in ("XDG_RUNTIME_DIR", "DBUS_SESSION_BUS_ADDRESS")}
        ours = set(fx.get("ours") or [])
        try:
            _os.getuid = lambda: int(fx.get("uid") or 1000)
            mod._runtime_dir_is_ours = lambda p: str(p) in ours
            mod._path_exists_safe = lambda p: bool(fx.get("bus_exists"))
            _os.environ.pop("XDG_RUNTIME_DIR", None)
            _os.environ.pop("DBUS_SESSION_BUS_ADDRESS", None)
            if fx.get("xdg_in"):
                _os.environ["XDG_RUNTIME_DIR"] = fx.get("xdg_in")
            self._fn()
            return "%s|%s" % (_os.environ.get("XDG_RUNTIME_DIR", ""), _os.environ.get("DBUS_SESSION_BUS_ADDRESS", "").replace("\\", "/"))
        finally:
            if saved_getuid is None:
                try:
                    del _os.getuid
                except AttributeError:
                    pass
            else:
                _os.getuid = saved_getuid
            mod._runtime_dir_is_ours = saved_ours
            mod._path_exists_safe = saved_exists
            for k in saved_env:
                _os.environ.pop(k, None)
            for k, v in saved_env.items():
                if v is not None:
                    _os.environ[k] = v

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
