"""twin for hermes_cli/gateway.py:find_windows_gateway_services."""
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
    PY_FN = "find_windows_gateway_services"
    C_FN = "find_windows_gateway_services"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Svc:
            def __init__(self, spec):
                self._spec = spec
            def name(self):
                return self._spec.get("name")
            def status(self):
                return self._spec.get("status")
            def pid(self):
                return self._spec.get("pid")
            def binpath(self):
                return self._spec.get("binpath") or ""
        class _Child:
            def __init__(self, pid):
                self.pid = pid
            def create_time(self):
                return 1000.0
        class _Parent:
            def __init__(self, pid):
                self.pid = pid
        class _Proc:
            def __init__(self, pid):
                self.pid = pid
            def create_time(self):
                return 1000.0
            def parents(self):
                for p in (fx.get("profile_processes") or []):
                    if p.get("pid") == self.pid:
                        return [_Parent(a) for a in (p.get("ancestors") or [])]
                return []
            def children(self, recursive=False):
                for p in (fx.get("profile_processes") or []):
                    if p.get("service_pid") == self.pid:
                        return [_Child(d) for d in (p.get("descendants") or [])]
                return []
        class _Access(Exception):
            pass
        fake_psutil = types.SimpleNamespace(AccessDenied=_Access, Process=_Proc, win_service_iter=lambda: [_Svc(s) for s in (fx.get("services") or [])])
        gw_stub = types.ModuleType("hermes_cli.gateway_windows")
        gw_stub.hermes_service_roots = lambda: ["/hermes"]
        gw_stub.hermes_owns_windows_service = lambda name, binpath, roots: bool(next((s.get("owned") for s in (fx.get("services") or []) if s.get("name") == name), False))
        saved_gw = sys.modules.get("hermes_cli.gateway_windows")
        procs = [types.SimpleNamespace(profile=p.get("profile"), path=Path("/p/" + (p.get("profile") or "x")), pid=p.get("pid"), create_time=1000.0) for p in (fx.get("profile_processes") or [])]
        try:
            sys.modules["hermes_cli.gateway_windows"] = gw_stub
            r = self._fn(psutil_module=fake_psutil, profile_processes=procs)
            if not r:
                return "0"
            return ";".join("%s:%s:%s:%s" % (s.name, s.profile, s.service_pid, s.gateway_pid) for s in r)
        finally:
            if saved_gw is None:
                sys.modules.pop("hermes_cli.gateway_windows", None)
            else:
                sys.modules["hermes_cli.gateway_windows"] = saved_gw

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
