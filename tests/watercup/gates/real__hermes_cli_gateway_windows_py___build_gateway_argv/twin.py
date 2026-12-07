"""twin for hermes_cli/gateway_windows.py:_build_gateway_argv."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway_windows.py"
    PY_FN = "_build_gateway_argv"
    C_FN = "_build_gateway_argv"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        gw_stub = types.ModuleType("hermes_cli.gateway")
        gw_stub.PROJECT_ROOT = "/proj"
        saved_gw = sys.modules.get("hermes_cli.gateway")
        saved = {k: getattr(mod, k, None) for k in ("_launcher_settings", "_resolve_detached_python", "_preserve_hermes_home_path", "_prepend_pythonpath", "_gateway_run_argv")}
        try:
            sys.modules["hermes_cli.gateway"] = gw_stub
            if saved.get("_launcher_settings") is not None:
                mod._launcher_settings = lambda home=None: ("/py/python.exe", "/work", "/home/u/.hermes", "--profile work")
            if saved.get("_resolve_detached_python") is not None:
                mod._resolve_detached_python = lambda p: (p, "/venv", [])
            if saved.get("_preserve_hermes_home_path") is not None:
                mod._preserve_hermes_home_path = lambda p: p
            if saved.get("_prepend_pythonpath") is not None:
                mod._prepend_pythonpath = lambda env, entries: env.__setitem__("PYTHONPATH", ";".join(entries))
            if saved.get("_gateway_run_argv") is not None:
                mod._gateway_run_argv = lambda exe, parg: [exe, "-m", "hermes_cli.main", "gateway", "run"] + (parg.split() if parg else [])
            argv, cwd, env = self._fn()
            return "|".join(argv) + "|" + cwd + "|" + env.get("HERMES_HOME", "")
        finally:
            if saved_gw is None:
                sys.modules.pop("hermes_cli.gateway", None)
            else:
                sys.modules["hermes_cli.gateway"] = saved_gw
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
