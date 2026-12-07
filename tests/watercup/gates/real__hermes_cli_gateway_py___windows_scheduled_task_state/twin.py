"""twin for hermes_cli/gateway.py:_windows_scheduled_task_state."""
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
    PY_FN = "_windows_scheduled_task_state"
    C_FN = "_windows_scheduled_task_state"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import shutil as _sh
        import subprocess as _sp
        stub = types.ModuleType("hermes_cli._subprocess_compat")
        stub.windows_hide_flags = lambda: 0
        saved_mod = sys.modules.get("hermes_cli._subprocess_compat")
        saved_win = mod.is_windows
        saved_which = _sh.which
        saved_run = _sp.run
        try:
            sys.modules["hermes_cli._subprocess_compat"] = stub
            mod.is_windows = lambda: bool(fx.get("is_windows"))
            _sh.which = lambda name: None if fx.get("no_powershell") else "/bin/" + name
            if fx.get("raise_os"):
                def _raise(*a, **kw):
                    raise OSError("boom")
                _sp.run = _raise
            else:
                _sp.run = lambda *a, **kw: types.SimpleNamespace(returncode=int(fx.get("returncode") or 0), stdout=fx.get("stdout") or "")
            r = self._fn(fx.get("task_name") or "HermesGateway")
            return r if r else "none"
        finally:
            if saved_mod is None:
                sys.modules.pop("hermes_cli._subprocess_compat", None)
            else:
                sys.modules["hermes_cli._subprocess_compat"] = saved_mod
            mod.is_windows = saved_win
            _sh.which = saved_which
            _sp.run = saved_run

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
