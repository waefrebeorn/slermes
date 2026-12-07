"""twin for hermes_cli/gateway.py:generate_systemd_unit."""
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
    PY_FN = "generate_systemd_unit"
    C_FN = "generate_systemd_unit"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        launchers = types.ModuleType("hermes_cli._launchers")
        def _inst(root, args=None, module=None, python=None, home=None):
            if module:
                return "%s -m %s" % (python, module)
            return "%s %s" % (python, " ".join(args or []))
        launchers.installation_command = _inst
        bundled = types.ModuleType("hermes_cli.gateway_bundled_env")
        bundled.systemd_bundled_env_block = lambda p: ""
        saved_l = sys.modules.get("hermes_cli._launchers")
        saved_b = sys.modules.get("hermes_cli.gateway_bundled_env")
        saved = {k: getattr(mod, k, None) for k in ("get_python_path", "_stable_service_working_dir", "_build_service_path_dirs", "_append_node_dir_for_service", "resolve_systemd_timeout_stop_sec", "_get_restart_drain_timeout", "_get_cron_drain_timeout", "get_hermes_home", "_profile_arg", "_systemd_watchdog_seconds", "_build_user_local_paths", "_build_wsl_interop_paths", "_ld_library_path_line", "_systemd_command", "get_systemd_unit_path", "PROJECT_ROOT")}
        try:
            sys.modules["hermes_cli._launchers"] = launchers
            sys.modules["hermes_cli.gateway_bundled_env"] = bundled
            mod.get_python_path = lambda: "/py/python"
            mod._stable_service_working_dir = lambda: "/work"
            mod.PROJECT_ROOT = Path("/proj")
            mod._build_service_path_dirs = lambda root=None: ["/pd"]
            def _append(entries, root=None):
                entries.append("/node/bin")
            mod._append_node_dir_for_service = _append
            mod.resolve_systemd_timeout_stop_sec = lambda a, b: fx.get("timeout_stop")
            mod._get_restart_drain_timeout = lambda: 30.0
            mod._get_cron_drain_timeout = lambda: 40.0
            mod.get_hermes_home = lambda: Path("/home/u/.hermes")
            mod._profile_arg = lambda home, default_root=None: ""
            mod._systemd_watchdog_seconds = lambda home=None: 0
            mod._build_user_local_paths = lambda home, entries: []
            mod._build_wsl_interop_paths = lambda entries: []
            mod._ld_library_path_line = lambda system=False, target_home_dir=None: ""
            mod._systemd_command = lambda c: c
            mod.get_systemd_unit_path = lambda system=False: Path("/unit/hermes-gateway.service")
            text = self._fn(system=False)
            keep = []
            for line in text.splitlines():
                s = line.replace("\\", "/")
                if s.startswith(("Description=", "Type=", "ExecStart=", "TimeoutStopSec=", "WantedBy=")) or "PATH=" in s:
                    keep.append(s)
            return "|".join(keep)
        finally:
            if saved_l is None:
                sys.modules.pop("hermes_cli._launchers", None)
            else:
                sys.modules["hermes_cli._launchers"] = saved_l
            if saved_b is None:
                sys.modules.pop("hermes_cli.gateway_bundled_env", None)
            else:
                sys.modules["hermes_cli.gateway_bundled_env"] = saved_b
            for k, v in saved.items():
                if v is not None:
                    setattr(mod, k, v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
