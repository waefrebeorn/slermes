"""twin for hermes_cli/gateway.py:get_gateway_runtime_snapshot."""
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
    PY_FN = "get_gateway_runtime_snapshot"
    C_FN = "get_gateway_runtime_snapshot"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        const_stub = types.ModuleType("hermes_constants")
        const_stub.is_container = lambda: bool(fx.get("is_container"))
        saved_const = sys.modules.get("hermes_constants")
        saved = (mod.find_gateway_pids, mod.is_termux, mod.is_linux, mod.supports_systemd_services, mod._probe_systemd_service_running, mod._service_scope_label, mod.get_systemd_unit_path, mod._s6_gateway_snapshot)
        import tempfile
        td = Path(tempfile.mkdtemp())
        unit = td / "hermes-gateway.service"
        if fx.get("installed"):
            unit.write_text("x")
        try:
            sys.modules["hermes_constants"] = const_stub
            mod.find_gateway_pids = lambda: list(range(int(fx.get("npids") or 0)))
            mod.is_termux = lambda: bool(fx.get("is_termux"))
            mod.is_linux = lambda: bool(fx.get("is_linux"))
            mod._s6_gateway_snapshot = lambda pids: None
            mod.supports_systemd_services = lambda: bool(fx.get("supports_systemd"))
            mod._probe_systemd_service_running = lambda system=False: (bool(fx.get("selected_system")), bool(fx.get("running")))
            mod._service_scope_label = lambda system=False: "system" if system else "user"
            mod.get_systemd_unit_path = lambda system=False: unit
            r = self._fn(system=bool(fx.get("system")))
            return "%s|%s|%s|%s" % (r.manager, "1" if r.service_installed else "0", "1" if r.service_running else "0", len(r.gateway_pids))
        finally:
            if saved_const is None:
                sys.modules.pop("hermes_constants", None)
            else:
                sys.modules["hermes_constants"] = saved_const
            mod.find_gateway_pids, mod.is_termux, mod.is_linux, mod.supports_systemd_services, mod._probe_systemd_service_running, mod._service_scope_label, mod.get_systemd_unit_path, mod._s6_gateway_snapshot = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
