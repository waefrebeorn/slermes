"""twin for hermes_cli/gateway_windows.py:stop."""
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
    PY_FN = "stop"
    C_FN = "stop"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        status_stub = types.ModuleType("gateway.status")
        status_stub.get_running_pid = lambda *a, **kw: fx.get("running_pid")
        saved_status = sys.modules.get("gateway.status")
        saved = {k: getattr(mod, k, None) for k in ("_clear_start_attestation", "_collect_gateway_stop_pids", "_gateway_pid_identities", "_drain_gateway_pid", "_windows_stop_drain_timeout", "is_task_registered", "_force_terminate_known_gateway_pids", "_wait_for_gateway_absent")}
        import io as _io, contextlib as _cl
        _buf = _io.StringIO()
        try:
            sys.modules["gateway.status"] = status_stub
            if saved.get("_clear_start_attestation") is not None:
                mod._clear_start_attestation = lambda *a, **kw: None
            if saved.get("_collect_gateway_stop_pids") is not None:
                mod._collect_gateway_stop_pids = lambda pid=None: [pid] if pid else []
            if saved.get("_gateway_pid_identities") is not None:
                mod._gateway_pid_identities = lambda pids: {}
            if saved.get("_drain_gateway_pid") is not None:
                mod._drain_gateway_pid = lambda pid, timeout: True
            if saved.get("_windows_stop_drain_timeout") is not None:
                mod._windows_stop_drain_timeout = lambda: 5.0
            if saved.get("is_task_registered") is not None:
                mod.is_task_registered = lambda: False
            if saved.get("_force_terminate_known_gateway_pids") is not None:
                mod._force_terminate_known_gateway_pids = lambda identities: 0
            if saved.get("_wait_for_gateway_absent") is not None:
                mod._wait_for_gateway_absent = lambda *a, **kw: True
            with _cl.redirect_stdout(_buf):
                self._fn()
            return "done" if _buf.getvalue().strip() else "silent"
        finally:
            if saved_status is None:
                sys.modules.pop("gateway.status", None)
            else:
                sys.modules["gateway.status"] = saved_status
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
