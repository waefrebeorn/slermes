"""twin for hermes_cli/gateway.py:find_profile_gateway_processes."""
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
    PY_FN = "find_profile_gateway_processes"
    C_FN = "find_profile_gateway_processes"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        td = Path(tempfile.mkdtemp())
        profs = [types.SimpleNamespace(name=p.get("name"), path=td / (p.get("name") or "x")) for p in (fx.get("profiles") or [])]
        pidmap = {p.get("name"): p.get("pid") for p in (fx.get("profiles") or [])}
        prof_stub = types.ModuleType("hermes_cli.profiles")
        prof_stub.list_profiles = lambda: list(profs)
        status_stub = types.ModuleType("gateway.status")
        def _gr(pidfile, cleanup_stale=True):
            return pidmap.get(Path(pidfile).parent.name)
        status_stub.get_running_pid = _gr
        status_stub.get_running_pid_identity_strict = lambda p: (pidmap.get(Path(p).parent.name), 0.0) if pidmap.get(Path(p).parent.name) else None
        saved_p = sys.modules.get("hermes_cli.profiles")
        saved_s = sys.modules.get("gateway.status")
        try:
            sys.modules["hermes_cli.profiles"] = prof_stub
            sys.modules["gateway.status"] = status_stub
            r = self._fn(exclude_pids=set(fx.get("exclude") or []))
            return ",".join("%s:%s" % (p.profile, p.pid) for p in r)
        finally:
            if saved_p is None:
                sys.modules.pop("hermes_cli.profiles", None)
            else:
                sys.modules["hermes_cli.profiles"] = saved_p
            if saved_s is None:
                sys.modules.pop("gateway.status", None)
            else:
                sys.modules["gateway.status"] = saved_s

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
