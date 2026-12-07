"""twin for hermes_cli/gateway.py:_select_systemd_scope."""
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
    PY_FN = "_select_systemd_scope"
    C_FN = "_select_systemd_scope"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        td = Path(tempfile.mkdtemp())
        sys_p = td / "sys.service"
        user_p = td / "user.service"
        if fx.get("system_exists"):
            sys_p.write_text("x")
        if fx.get("user_exists"):
            user_p.write_text("x")
        saved = mod.get_systemd_unit_path
        calls = {"n": 0}
        try:
            def _fake(system=False):
                calls["n"] += 1
                return sys_p if system else user_p
            mod.get_systemd_unit_path = _fake
            r = self._fn(bool(fx.get("system")))
            return "%s|%d" % ("1" if r else "0", calls["n"])
        finally:
            mod.get_systemd_unit_path = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
