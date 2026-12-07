"""twin for hermes_cli/gateway.py:find_gateway_pids."""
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
    PY_FN = "find_gateway_pids"
    C_FN = "find_gateway_pids"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os
        saved = (mod._owned_gateway_pid, mod._get_service_pids, mod.supports_systemd_services, mod._scan_gateway_pids)
        saved_getpid = _os.getpid
        seen = {}
        try:
            _os.getpid = lambda: 9999
            mod._owned_gateway_pid = lambda: fx.get("owned")
            mod._get_service_pids = lambda all_profiles=False: list(fx.get("service_pids") or [])
            mod.supports_systemd_services = lambda: bool(fx.get("supports_systemd"))
            def _fake_scan(exclude, all_profiles=False, include_restart_managers=False):
                seen.update(all_profiles=all_profiles, irm=include_restart_managers)
                return list(fx.get("scan_pids") or [])
            mod._scan_gateway_pids = _fake_scan
            r = self._fn(exclude_pids=set(fx.get("exclude") or []), all_profiles=bool(fx.get("all_profiles")))
            return ",".join(str(p) for p in r)
        finally:
            mod._owned_gateway_pid, mod._get_service_pids, mod.supports_systemd_services, mod._scan_gateway_pids = saved
            _os.getpid = saved_getpid

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
