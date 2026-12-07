"""twin for hermes_cli/gateway_windows.py:status."""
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
    PY_FN = "status"
    C_FN = "status"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        legacy_stub = types.ModuleType("hermes_cli.gateway_windows_legacy")
        legacy_stub.warn_legacy_launchers = lambda: None
        saved_legacy = sys.modules.get("hermes_cli.gateway_windows_legacy")
        saved = {k: getattr(mod, k, None) for k in ("_print_start_attestation_warning", "get_task_name", "is_task_registered", "is_startup_entry_installed", "_gateway_pids")}
        import io as _io, contextlib as _cl
        _buf = _io.StringIO()
        try:
            sys.modules["hermes_cli.gateway_windows_legacy"] = legacy_stub
            if saved.get("_print_start_attestation_warning") is not None:
                mod._print_start_attestation_warning = lambda: None
            if saved.get("get_task_name") is not None:
                mod.get_task_name = lambda: "HermesGateway"
            if saved.get("is_task_registered") is not None:
                mod.is_task_registered = lambda: False
            if saved.get("is_startup_entry_installed") is not None:
                mod.is_startup_entry_installed = lambda: False
            if saved.get("_gateway_pids") is not None:
                mod._gateway_pids = lambda: []
            with _cl.redirect_stdout(_buf):
                self._fn()
            return "notinstalled" if "not installed" in _buf.getvalue() else "other"
        finally:
            if saved_legacy is None:
                sys.modules.pop("hermes_cli.gateway_windows_legacy", None)
            else:
                sys.modules["hermes_cli.gateway_windows_legacy"] = saved_legacy
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
