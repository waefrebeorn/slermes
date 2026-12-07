"""twin for hermes_cli/gateway_windows.py:_launch_elevated_gateway_command."""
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
    PY_FN = "_launch_elevated_gateway_command"
    C_FN = "_launch_elevated_gateway_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        shell_calls = []
        fake_ctypes = types.SimpleNamespace(windll=types.SimpleNamespace(shell32=types.SimpleNamespace(ShellExecuteW=lambda *a: shell_calls.append(a) or 42)))
        saved = {k: getattr(mod, k, None) for k in ("_current_profile_cli_args", "project_root_str", "ctypes")}
        try:
            if saved.get("_current_profile_cli_args") is not None:
                mod._current_profile_cli_args = lambda: []
            if saved.get("project_root_str") is not None:
                mod.project_root_str = lambda: "/proj"
            if saved.get("ctypes") is not None:
                mod.ctypes = fake_ctypes
            r = self._fn(fx.get("command") or "install")
            return str(r)
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
