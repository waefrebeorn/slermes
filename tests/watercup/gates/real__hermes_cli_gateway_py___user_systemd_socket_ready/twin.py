"""twin for hermes_cli/gateway.py:_user_systemd_socket_ready."""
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
    PY_FN = "_user_systemd_socket_ready"
    C_FN = "_user_systemd_socket_ready"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_exists = mod._path_exists_safe
        saved_dbus = mod._user_dbus_socket_path
        saved_priv = mod._user_systemd_private_socket_path
        seq = [bool(fx.get("dbus_exists")), bool(fx.get("private_exists"))]
        calls = {"n": 0}
        try:
            mod._user_dbus_socket_path = lambda: Path("/run/user/1000/bus")
            mod._user_systemd_private_socket_path = lambda: Path("/run/user/1000/systemd/private")
            def _exists(p):
                calls["n"] += 1
                return seq.pop(0) if seq else False
            mod._path_exists_safe = _exists
            r = self._fn()
            return "%s|%d" % ("1" if r else "0", calls["n"])
        finally:
            mod._path_exists_safe = saved_exists
            mod._user_dbus_socket_path = saved_dbus
            mod._user_systemd_private_socket_path = saved_priv

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
