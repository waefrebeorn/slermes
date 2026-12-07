"""twin for hermes_cli/gateway.py:_is_service_running."""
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
    PY_FN = "_is_service_running"
    C_FN = "_is_service_running"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        td = Path(tempfile.mkdtemp())
        plist = td / "ai.hermes.gateway.plist"
        if fx.get("plist_exists"):
            plist.write_text("x")
        saved = (mod.supports_systemd_services, mod._systemd_unit_is_active, mod.is_macos, mod.get_launchd_plist_path, mod.get_launchd_label, mod._launchd_service_registered, mod.find_gateway_pids)
        seq = [bool(fx.get("active_user")), bool(fx.get("active_system"))]
        try:
            mod.supports_systemd_services = lambda: bool(fx.get("supports_systemd"))
            mod._systemd_unit_is_active = lambda system=False: seq.pop(0) if seq else False
            mod.is_macos = lambda: bool(fx.get("is_macos"))
            mod.get_launchd_plist_path = lambda: plist
            mod.get_launchd_label = lambda: "ai.hermes.gateway"
            mod._launchd_service_registered = lambda label, timeout=5: bool(fx.get("launchd_registered"))
            mod.find_gateway_pids = lambda: list(range(int(fx.get("pids_count") or 0)))
            return "1" if self._fn() else "0"
        finally:
            mod.supports_systemd_services, mod._systemd_unit_is_active, mod.is_macos, mod.get_launchd_plist_path, mod.get_launchd_label, mod._launchd_service_registered, mod.find_gateway_pids = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
