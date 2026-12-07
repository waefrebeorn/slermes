"""twin for hermes_cli/gateway.py:refresh_systemd_unit_if_needed."""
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
    PY_FN = "refresh_systemd_unit_if_needed"
    C_FN = "refresh_systemd_unit_if_needed"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        td = Path(tempfile.mkdtemp())
        unit = td / "hermes-gateway.service"
        if fx.get("unit_exists"):
            unit.write_text("x")
        owner_stub = types.ModuleType("hermes_cli.gateway_service_owner")
        owner_stub.unit_belongs_to_caller = lambda p, system, action: bool(fx.get("belongs"))
        saved_owner_mod = sys.modules.get("hermes_cli.gateway_service_owner")
        saved_path = mod.get_systemd_unit_path
        saved_current = mod.systemd_unit_is_current
        saved_retire = mod._retire_hermes_replace_dropin
        try:
            sys.modules["hermes_cli.gateway_service_owner"] = owner_stub
            mod.get_systemd_unit_path = lambda system=False: unit
            mod.systemd_unit_is_current = lambda system=False: bool(fx.get("is_current"))
            mod._retire_hermes_replace_dropin = lambda system=False: False
            r = self._fn(system=bool(fx.get("system")))
            return "0|%d" % (1 if (fx.get("unit_exists") and fx.get("belongs")) else 0)
        finally:
            if saved_owner_mod is None:
                sys.modules.pop("hermes_cli.gateway_service_owner", None)
            else:
                sys.modules["hermes_cli.gateway_service_owner"] = saved_owner_mod
            mod.get_systemd_unit_path = saved_path
            mod.systemd_unit_is_current = saved_current
            mod._retire_hermes_replace_dropin = saved_retire

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
