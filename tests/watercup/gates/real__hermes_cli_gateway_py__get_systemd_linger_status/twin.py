"""twin for hermes_cli/gateway.py:get_systemd_linger_status."""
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
    PY_FN = "get_systemd_linger_status"
    C_FN = "get_systemd_linger_status"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import shutil as _sh
        saved_t = mod.is_termux
        saved_l = mod.is_linux
        saved_which = _sh.which
        try:
            mod.is_termux = lambda: bool(fx.get("is_termux"))
            mod.is_linux = lambda: bool(fx.get("is_linux"))
            _sh.which = lambda name: "/usr/bin/loginctl" if fx.get("has_loginctl") else None
            r = self._fn(fx.get("username"))
            return "%s|%s" % (r[0] if r[0] is not None else "none", r[1])
        finally:
            mod.is_termux = saved_t
            mod.is_linux = saved_l
            _sh.which = saved_which

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
