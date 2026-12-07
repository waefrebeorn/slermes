"""twin for hermes_cli/gateway.py:systemd_stop."""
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
    PY_FN = "systemd_stop"
    C_FN = "systemd_stop"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import io as _io
        import contextlib as _cl
        calls = []
        saved_pre = mod._systemd_scope_preamble
        saved_ref = mod.gateway_service_owner.refuse_foreign_systemd_unit
        saved_name = mod.get_service_name
        saved_label = mod._service_scope_label
        saved_run = mod._run_systemctl
        saved_sync = mod._sync_hermes_home_from_systemd_unit
        saved_mark = mod._mark_planned_stop
        _buf = _io.StringIO()
        try:
            mod._systemd_scope_preamble = lambda action, system=False, **kw: calls.append("preamble:" + action) or bool(fx.get("preamble_system"))
            mod.gateway_service_owner.refuse_foreign_systemd_unit = lambda action, system: calls.append("refuse:%s:%s" % (action, "1" if system else "0"))
            mod._sync_hermes_home_from_systemd_unit = lambda system=False: calls.append("sync:%s" % ("1" if system else "0"))
            mod._mark_planned_stop = lambda: calls.append("mark")
            mod.get_service_name = lambda: "hermes-gateway"
            mod._service_scope_label = lambda system=False: "system" if system else "user"
            mod._run_systemctl = lambda args, system=False, **kw: calls.append("run:" + " ".join(args))
            with _cl.redirect_stdout(_buf):
                self._fn(system=bool(fx.get("system")))
            return "%s|%s" % ("|".join(calls), _buf.getvalue().strip())
        finally:
            mod._systemd_scope_preamble = saved_pre
            mod.gateway_service_owner.refuse_foreign_systemd_unit = saved_ref
            mod._sync_hermes_home_from_systemd_unit = saved_sync
            mod._mark_planned_stop = saved_mark
            mod.get_service_name = saved_name
            mod._service_scope_label = saved_label
            mod._run_systemctl = saved_run

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
