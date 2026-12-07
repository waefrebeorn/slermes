"""twin for hermes_cli/gateway.py:systemd_uninstall."""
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
    PY_FN = "systemd_uninstall"
    C_FN = "systemd_uninstall"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import io as _io
        import contextlib as _cl
        import tempfile
        td = Path(tempfile.mkdtemp())
        unit = td / "hermes-gateway.service"
        unit.write_text("x")
        calls = []
        saved_pre = mod._systemd_scope_preamble
        saved_ref = mod.gateway_service_owner.refuse_foreign_systemd_unit
        saved_name = mod.get_service_name
        saved_label = mod._service_scope_label
        saved_run = mod._run_systemctl
        saved_belongs = mod._systemd_unit_belongs_to_current_home
        saved_path = mod.get_systemd_unit_path
        _buf = _io.StringIO()
        try:
            mod._systemd_scope_preamble = lambda action, system=False, **kw: calls.append("preamble:" + action) or bool(fx.get("preamble_system"))
            mod._systemd_unit_belongs_to_current_home = lambda system=False: bool(fx.get("belongs"))
            mod.get_service_name = lambda: "hermes-gateway"
            mod._service_scope_label = lambda system=False: "system" if system else "user"
            mod.get_systemd_unit_path = lambda system=False: unit
            mod._run_systemctl = lambda args, system=False, **kw: calls.append("run:" + " ".join(args))
            with _cl.redirect_stdout(_buf):
                self._fn(system=bool(fx.get("system")))
            printed = _buf.getvalue().strip()
            body = "|".join(calls)
            if printed:
                body += "|" + printed.replace(str(unit), "UNITFILE").replace(str(unit).replace("\\", "/"), "UNITFILE")
            return body
        finally:
            mod._systemd_scope_preamble = saved_pre
            mod.gateway_service_owner.refuse_foreign_systemd_unit = saved_ref
            mod._systemd_unit_belongs_to_current_home = saved_belongs
            mod.get_systemd_unit_path = saved_path
            mod.get_service_name = saved_name
            mod._service_scope_label = saved_label
            mod._run_systemctl = saved_run

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
