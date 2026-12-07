"""twin for hermes_cli/gateway_windows.py:uninstall."""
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
    PY_FN = "uninstall"
    C_FN = "uninstall"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        saved = {k: getattr(mod, k, None) for k in ("get_task_name", "get_task_script_path", "is_task_registered", "is_startup_entry_installed", "get_startup_entry_path", "_legacy_startup_entry_path", "_exec_schtasks", "_remove_startup_entries")}
        setup_stub = types.ModuleType("hermes_cli.setup")
        setup_stub.prompt_yes_no = lambda *a, **kw: False
        saved_setup = sys.modules.get("hermes_cli.setup")
        import io as _io, contextlib as _cl
        _buf = _io.StringIO()
        try:
            if saved.get("get_task_name") is not None:
                mod.get_task_name = lambda: "HermesGateway"
            if saved.get("get_task_script_path") is not None:
                mod.get_task_script_path = lambda: td / "gateway.cmd"
            if saved.get("is_task_registered") is not None:
                mod.is_task_registered = lambda: False
            if saved.get("is_startup_entry_installed") is not None:
                mod.is_startup_entry_installed = lambda: False
            if saved.get("get_startup_entry_path") is not None:
                mod.get_startup_entry_path = lambda: td / "gw.vbs"
            if saved.get("_legacy_startup_entry_path") is not None:
                mod._legacy_startup_entry_path = lambda: td / "gw.cmd"
            sys.modules["hermes_cli.setup"] = setup_stub
            _remove_calls = []
            if saved.get("_remove_startup_entries") is not None:
                mod._remove_startup_entries = lambda: _remove_calls.append(1) or ([], [])
            with _cl.redirect_stdout(_buf):
                self._fn()
            return "done" if (_buf.getvalue().strip() or _remove_calls) else "silent"
        finally:
            if saved_setup is None:
                sys.modules.pop("hermes_cli.setup", None)
            else:
                sys.modules["hermes_cli.setup"] = saved_setup
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
