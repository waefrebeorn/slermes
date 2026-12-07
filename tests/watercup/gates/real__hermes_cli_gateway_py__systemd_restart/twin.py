"""twin for hermes_cli/gateway.py:systemd_restart."""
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
    PY_FN = "systemd_restart"
    C_FN = "systemd_restart"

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
        saved_refres = mod.refresh_systemd_unit_if_needed
        saved_mainpid = mod._systemd_main_pid
        saved_wait = mod._wait_for_systemd_service_restart
        saved_wedged = mod.probe_gateway_loop_liveness
        saved_esc = mod._escalate_wedged_gateway
        stub = types.ModuleType("gateway.status")
        stub.get_running_pid = lambda *a, **kw: None
        saved_gmod = sys.modules.get("gateway.status")
        _buf = _io.StringIO()
        try:
            sys.modules["gateway.status"] = stub
            mod._systemd_scope_preamble = lambda action, system=False, **kw: calls.append("preamble:" + action) or bool(fx.get("preamble_system"))
            mod.gateway_service_owner.refuse_foreign_systemd_unit = lambda action, system: calls.append("refuse:%s:%s" % (action, "1" if system else "0"))
            mod.refresh_systemd_unit_if_needed = lambda system=False: calls.append("refresh:%s" % ("1" if system else "0"))
            mod._systemd_main_pid = lambda system=False: None
            mod.probe_gateway_loop_liveness = lambda pid: "alive"
            mod._escalate_wedged_gateway = lambda pid: calls.append("escalate")
            mod.get_service_name = lambda: "hermes-gateway"
            mod._service_scope_label = lambda system=False: "system" if system else "user"
            def _fake_run(args, system=False, **kw):
                calls.append("run:" + " ".join(args))
                return types.SimpleNamespace(returncode=0, stdout="", stderr="")
            mod._run_systemctl = _fake_run
            mod._wait_for_systemd_service_restart = lambda system=False, previous_pid=None: calls.append("wait") or True
            with _cl.redirect_stdout(_buf):
                self._fn(system=bool(fx.get("system")))
            printed = _buf.getvalue().strip()
            return "|".join(calls) + ("|" + printed if printed else "")
        finally:
            if saved_gmod is None:
                sys.modules.pop("gateway.status", None)
            else:
                sys.modules["gateway.status"] = saved_gmod
            mod._systemd_scope_preamble = saved_pre
            mod.gateway_service_owner.refuse_foreign_systemd_unit = saved_ref
            mod.refresh_systemd_unit_if_needed = saved_refres
            mod._systemd_main_pid = saved_mainpid
            mod.probe_gateway_loop_liveness = saved_wedged
            mod._escalate_wedged_gateway = saved_esc
            mod.get_service_name = saved_name
            mod._service_scope_label = saved_label
            mod._run_systemctl = saved_run
            mod._wait_for_systemd_service_restart = saved_wait

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
