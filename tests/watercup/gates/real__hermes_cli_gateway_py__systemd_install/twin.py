"""twin for hermes_cli/gateway.py:systemd_install."""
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
    PY_FN = "systemd_install"
    C_FN = "systemd_install"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        owner_stub = types.ModuleType("hermes_cli.gateway_service_owner")
        owner_stub.unit_belongs_to_caller = lambda p, system, action, run_as_user=None: bool(fx.get("belongs"))
        saved_om = sys.modules.get("hermes_cli.gateway_service_owner")
        saved_root = mod._require_root_for_system_service
        saved_path = mod.get_systemd_unit_path
        calls = {"root": 0}
        try:
            sys.modules["hermes_cli.gateway_service_owner"] = owner_stub
            mod._require_root_for_system_service = lambda action: calls.__setitem__("root", calls["root"] + 1)
            mod.get_systemd_unit_path = lambda system=False: Path("/unit/hermes-gateway.service")
            try:
                self._fn(force=False, system=bool(fx.get("system")))
                return "ok"
            except SystemExit as e:
                return "exit:%s|root:%d|owner:%s" % (e.code, calls["root"], "1" if fx.get("system") else "0")
        finally:
            if saved_om is None:
                sys.modules.pop("hermes_cli.gateway_service_owner", None)
            else:
                sys.modules["hermes_cli.gateway_service_owner"] = saved_om
            mod._require_root_for_system_service = saved_root
            mod.get_systemd_unit_path = saved_path

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
