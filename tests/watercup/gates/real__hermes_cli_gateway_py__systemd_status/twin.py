"""twin for hermes_cli/gateway.py:systemd_status."""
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
    PY_FN = "systemd_status"
    C_FN = "systemd_status"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        td = Path(tempfile.mkdtemp())
        unit = td / "missing.service"
        saved_sel = mod._select_systemd_scope
        saved_path = mod.get_systemd_unit_path
        saved_name = mod.get_service_name
        saved_label = mod._service_scope_label
        saved_bits = mod._systemd_cli_bits
        saved_print = mod._print_service_not_installed
        calls = {"n": 0}
        try:
            mod._select_systemd_scope = lambda system=False: bool(fx.get("selected_system"))
            mod.get_systemd_unit_path = lambda system=False: unit
            mod.get_service_name = lambda: "hermes-gateway"
            mod._service_scope_label = lambda system=False: "user"
            mod._systemd_cli_bits = lambda system=False: ("", "", "--user ")
            mod._print_service_not_installed = lambda system=False: calls.__setitem__("n", calls["n"] + 1)
            self._fn(system=bool(fx.get("system")))
            return "printed-not-installed" if calls["n"] else "other"
        finally:
            mod._select_systemd_scope = saved_sel
            mod.get_systemd_unit_path = saved_path
            mod.get_service_name = saved_name
            mod._service_scope_label = saved_label
            mod._systemd_cli_bits = saved_bits
            mod._print_service_not_installed = saved_print

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
