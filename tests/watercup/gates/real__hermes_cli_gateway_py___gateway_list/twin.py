"""twin for hermes_cli/gateway.py:_gateway_list."""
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
    PY_FN = "_gateway_list"
    C_FN = "_gateway_list"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import io as _io
        import contextlib as _cl
        import tempfile
        td = Path(tempfile.mkdtemp())
        profs = []
        for p in (fx.get("profiles") or []):
            profs.append(types.SimpleNamespace(name=p.get("name"), path=td / (p.get("name") or "x"), gateway_running=bool(p.get("gateway_running"))))
        stub = types.ModuleType("hermes_cli.profiles")
        stub.list_profiles = lambda: list(profs)
        stub.get_active_profile_name = lambda: fx.get("current")
        status_stub = types.ModuleType("gateway.status")
        pidmap = {p.get("name"): p.get("pid") for p in (fx.get("profiles") or [])}
        def _gr(pidfile, cleanup_stale=True):
            return pidmap.get(Path(pidfile).parent.name)
        status_stub.get_running_pid = _gr
        saved_profiles = sys.modules.get("hermes_cli.profiles")
        saved_status = sys.modules.get("gateway.status")
        saved_multi = mod.named_profile_served_by_running_multiplexer
        _buf = _io.StringIO()
        try:
            sys.modules["hermes_cli.profiles"] = stub
            sys.modules["gateway.status"] = status_stub
            mod.named_profile_served_by_running_multiplexer = lambda name: bool(fx.get("multiplexed"))
            with _cl.redirect_stdout(_buf):
                self._fn()
            return "|".join(_buf.getvalue().splitlines())
        finally:
            if saved_profiles is None:
                sys.modules.pop("hermes_cli.profiles", None)
            else:
                sys.modules["hermes_cli.profiles"] = saved_profiles
            if saved_status is None:
                sys.modules.pop("gateway.status", None)
            else:
                sys.modules["gateway.status"] = saved_status
            mod.named_profile_served_by_running_multiplexer = saved_multi

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
