"""twin for hermes_cli/gateway.py:_systemctl_cmd."""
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
    PY_FN = "_systemctl_cmd"
    C_FN = "_systemctl_cmd"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._ensure_user_systemd_env
        calls = {"n": 0}
        try:
            mod._ensure_user_systemd_env = lambda: calls.__setitem__("n", calls["n"] + 1)
            r = self._fn(bool(fx.get("system")))
            return "%s|%d" % (" ".join(r), calls["n"])
        finally:
            mod._ensure_user_systemd_env = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
