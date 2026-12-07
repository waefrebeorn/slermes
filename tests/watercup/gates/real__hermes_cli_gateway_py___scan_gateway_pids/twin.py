"""twin for hermes_cli/gateway.py:_scan_gateway_pids."""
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
    PY_FN = "_scan_gateway_pids"
    C_FN = "_scan_gateway_pids"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os
        import subprocess as _sp
        def _profile_flag(command):
            toks = command.split()
            for i, t in enumerate(toks):
                if t == "--profile" and i + 1 < len(toks):
                    return toks[i + 1]
                if t.startswith("--profile="):
                    return t.split("=", 1)[1]
            return None
        status_stub = types.ModuleType("gateway.status")
        status_stub.looks_like_gateway_command_line = lambda c: "gateway run" in c
        status_stub.looks_like_gateway_runtime_command_line = lambda c: False
        status_stub.profile_flag_value = _profile_flag
        status_stub.hermes_home_assignments = lambda c: "HERMES_HOME=" in c
        status_stub.command_line_names_hermes_home = lambda cmd_lc, home_lc: home_lc in cmd_lc
        dash_stub = types.ModuleType("hermes_cli.dashboard_procs")
        owner_map = {int(k): v for k, v in (fx.get("owner_homes") or {}).items()}
        dash_stub._hermes_home_for_pid = lambda pid: owner_map.get(pid)
        dash_stub._normalized_home_for_compare = lambda p: __import__("re").sub(r"^[a-z]:", "", str(p).replace("\\", "/").rstrip("/").lower())
        guard_stub = types.ModuleType("hermes_cli.gateway_migrate_guards")
        guard_stub.pid_is_other_users = lambda pid: pid in set(fx.get("other_users") or [])
        saved_s = sys.modules.get("gateway.status")
        saved_d = sys.modules.get("hermes_cli.dashboard_procs")
        saved_g = sys.modules.get("hermes_cli.gateway_migrate_guards")
        saved = (mod._get_ancestor_pids, mod.get_hermes_home, mod.is_windows, mod._profile_arg, mod._home_owns_bare_service_name)
        saved_getpid = _os.getpid
        saved_run = _sp.run
        try:
            sys.modules["gateway.status"] = status_stub
            sys.modules["hermes_cli.dashboard_procs"] = dash_stub
            sys.modules["hermes_cli.gateway_migrate_guards"] = guard_stub
            mod._get_ancestor_pids = lambda: {9999}
            mod.get_hermes_home = lambda: Path("/home/u/.hermes")
            mod.is_windows = lambda: False
            mod._profile_arg = lambda home, default_root=None: fx.get("profile_arg") or ""
            mod._home_owns_bare_service_name = lambda p: True
            _os.getpid = lambda: 9999
            _sp.run = lambda *a, **kw: types.SimpleNamespace(returncode=0, stdout=fx.get("ps_output") or "")
            r = self._fn(set(), all_profiles=False)
            return ",".join(str(p) for p in r)
        finally:
            if saved_s is None:
                sys.modules.pop("gateway.status", None)
            else:
                sys.modules["gateway.status"] = saved_s
            if saved_d is None:
                sys.modules.pop("hermes_cli.dashboard_procs", None)
            else:
                sys.modules["hermes_cli.dashboard_procs"] = saved_d
            if saved_g is None:
                sys.modules.pop("hermes_cli.gateway_migrate_guards", None)
            else:
                sys.modules["hermes_cli.gateway_migrate_guards"] = saved_g
            mod._get_ancestor_pids, mod.get_hermes_home, mod.is_windows, mod._profile_arg, mod._home_owns_bare_service_name = saved
            _os.getpid = saved_getpid
            _sp.run = saved_run

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
