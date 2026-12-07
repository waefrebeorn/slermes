"""twin for hermes_cli/gateway.py:_wait_for_systemd_service_restart."""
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
    PY_FN = "_wait_for_systemd_service_restart"
    C_FN = "_wait_for_systemd_service_restart"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import io as _io
        import contextlib as _cl
        stub = types.ModuleType("gateway.status")
        stub.get_running_pid = lambda: fx.get("new_pid")
        saved_mod = sys.modules.get("gateway.status")
        saved_name = mod.get_service_name
        saved_label = mod._service_scope_label
        saved_timeout = mod._systemd_restart_wait_timeout
        saved_props = mod._read_systemd_unit_properties
        saved_status = mod._read_gateway_runtime_status
        _buf = _io.StringIO()
        try:
            sys.modules["gateway.status"] = stub
            mod.get_service_name = lambda: "hermes-gateway"
            mod._service_scope_label = lambda system=False: "user"
            mod._systemd_restart_wait_timeout = lambda system=False: 5.0
            mod._read_systemd_unit_properties = lambda system=False: {"ActiveState": "active", "SubState": "running", "MainPID": str(fx.get("new_pid") or 0)}
            mod._read_gateway_runtime_status = lambda: {"gateway_state": fx.get("gateway_state"), "pid": fx.get("new_pid")}
            obs = []
            with _cl.redirect_stdout(_buf):
                r = self._fn(system=False, previous_pid=None, timeout=5.0, replacement_observed=obs)
            out = _buf.getvalue().replace("hermes gateway status", "slermes gateway status")
            lines = out.splitlines()
            return "%s|%s" % ("|".join(lines), "1" if r else "0")
        finally:
            if saved_mod is None:
                sys.modules.pop("gateway.status", None)
            else:
                sys.modules["gateway.status"] = saved_mod
            mod.get_service_name = saved_name
            mod._service_scope_label = saved_label
            mod._systemd_restart_wait_timeout = saved_timeout
            mod._read_systemd_unit_properties = saved_props
            mod._read_gateway_runtime_status = saved_status

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
