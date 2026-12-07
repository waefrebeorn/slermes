"""twin for hermes_cli/gateway.py:_recover_pending_systemd_restart."""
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
    PY_FN = "_recover_pending_systemd_restart"
    C_FN = "_recover_pending_systemd_restart"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import io as _io
        import contextlib as _cl
        stub = types.ModuleType("gateway.status")
        stub.read_runtime_status = lambda: {"restart_requested": bool(fx.get("restart_requested"))}
        saved_mod = sys.modules.get("gateway.status")
        saved_props = mod._read_systemd_unit_properties
        saved_run = mod._run_systemctl
        saved_wait = mod._wait_for_systemd_service_restart
        saved_name = mod.get_service_name
        saved_label = mod._service_scope_label
        calls = []
        _buf = _io.StringIO()
        try:
            sys.modules["gateway.status"] = stub
            mod._read_systemd_unit_properties = lambda system=False: dict(fx.get("props") or {})
            mod._run_systemctl = lambda args, system=False, **kw: calls.append(args[0])
            mod._wait_for_systemd_service_restart = lambda system=False, previous_pid=None: bool(fx.get("wait_result"))
            mod.get_service_name = lambda: "hermes-gateway"
            mod._service_scope_label = lambda system=False: "user"
            if fx.get("restart_exit_code"):
                mod.GATEWAY_SERVICE_RESTART_EXIT_CODE = int(fx.get("restart_exit_code"))
            with _cl.redirect_stdout(_buf):
                r = self._fn(system=False, previous_pid=None)
            printed = _buf.getvalue().strip()
            mid = (printed + "|" if printed else "") + (",".join(calls) + "|" if calls else "")
            return "%s%s" % (mid, "1" if r else "0")
        finally:
            if saved_mod is None:
                sys.modules.pop("gateway.status", None)
            else:
                sys.modules["gateway.status"] = saved_mod
            mod._read_systemd_unit_properties = saved_props
            mod._run_systemctl = saved_run
            mod._wait_for_systemd_service_restart = saved_wait
            mod.get_service_name = saved_name
            mod._service_scope_label = saved_label

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
