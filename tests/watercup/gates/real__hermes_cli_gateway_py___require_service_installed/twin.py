"""twin for hermes_cli/gateway.py:_require_service_installed."""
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
    PY_FN = "_require_service_installed"
    C_FN = "_require_service_installed"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        td = Path(tempfile.mkdtemp())
        unit = td / "hermes-gateway.service"
        if fx.get("unit_exists"):
            unit.write_text("x")
        saved_path = mod.get_systemd_unit_path
        saved_print = mod._print_service_not_installed
        calls = {"n": 0}
        try:
            mod.get_systemd_unit_path = lambda system=False: unit
            mod._print_service_not_installed = lambda system=False: calls.__setitem__("n", calls["n"] + 1)
            try:
                self._fn(fx.get("action") or "start", system=bool(fx.get("system")))
                return "ok"
            except SystemExit as e:
                return "exit:%s|printed" % e.code if calls["n"] else "exit:%s" % e.code
        finally:
            mod.get_systemd_unit_path = saved_path
            mod._print_service_not_installed = saved_print

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
