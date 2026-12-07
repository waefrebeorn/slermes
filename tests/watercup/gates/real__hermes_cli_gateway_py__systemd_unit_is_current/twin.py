"""twin for hermes_cli/gateway.py:systemd_unit_is_current."""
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
    PY_FN = "systemd_unit_is_current"
    C_FN = "systemd_unit_is_current"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        td = Path(tempfile.mkdtemp())
        unit = td / "hermes-gateway.service"
        if fx.get("unit_exists"):
            unit.write_text(fx.get("installed_text") or "")
        saved_sync = mod._sync_hermes_home_from_systemd_unit
        saved_path = mod.get_systemd_unit_path
        saved_gen = mod.generate_systemd_unit
        saved_user = mod._read_systemd_user_from_unit
        saved_norm = mod._normalize_service_definition
        calls = {"sync": 0}
        try:
            mod._sync_hermes_home_from_systemd_unit = lambda system=False: calls.__setitem__("sync", calls["sync"] + 1)
            mod.get_systemd_unit_path = lambda system=False: unit
            mod._read_systemd_user_from_unit = lambda p: fx.get("run_as_user")
            mod.generate_systemd_unit = lambda system=False, run_as_user=None: fx.get("expected_text") or ""
            mod._normalize_service_definition = lambda t: t
            r = self._fn(system=bool(fx.get("system")))
            return "%s|sync" % ("1" if r else "0")
        finally:
            mod._sync_hermes_home_from_systemd_unit = saved_sync
            mod.get_systemd_unit_path = saved_path
            mod.generate_systemd_unit = saved_gen
            mod._read_systemd_user_from_unit = saved_user
            mod._normalize_service_definition = saved_norm

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
