"""twin for hermes_cli/gateway.py:_user_systemd_private_socket_path."""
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
    PY_FN = "_user_systemd_private_socket_path"
    C_FN = "_user_systemd_private_socket_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._user_runtime_dir
        try:
            mod._user_runtime_dir = lambda: Path(fx.get("runtime_dir") or "/run/user/1000")
            r = self._fn()
            return str(r).replace("\\", "/")
        finally:
            mod._user_runtime_dir = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
