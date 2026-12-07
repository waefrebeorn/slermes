"""twin for hermes_cli/gateway_windows.py:_build_gateway_cmd_script."""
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
    PY_FN = "_build_gateway_cmd_script"
    C_FN = "_build_gateway_cmd_script"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {k: getattr(mod, k, None) for k in ("_resolve_detached_python", "_launcher_pythonpath_entries", "_gateway_run_argv", "_quote_cmd_script_arg", "_preserve_hermes_home_path")}
        try:
            if saved.get("_resolve_detached_python") is not None:
                mod._resolve_detached_python = lambda p: (p, "/venv", [])
            if saved.get("_launcher_pythonpath_entries") is not None:
                mod._launcher_pythonpath_entries = lambda extra: []
            if saved.get("_gateway_run_argv") is not None:
                mod._gateway_run_argv = lambda exe, parg: [exe, "-m", "hermes_cli.main", "gateway", "run"]
            s = self._fn("/py/python.exe", "/work", "/home/u/.hermes", "")
            lines = [ln for ln in s.splitlines() if ln.startswith("cd /d")]
            return lines[0] if lines else "none"
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
