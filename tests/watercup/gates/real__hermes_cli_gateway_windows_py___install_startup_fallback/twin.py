"""twin for hermes_cli/gateway_windows.py:_install_startup_fallback."""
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
    PY_FN = "_install_startup_fallback"
    C_FN = "_install_startup_fallback"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_reg = getattr(mod, "is_task_registered", None)
        saved_pids = getattr(mod, "_gateway_pids", None)
        import io as _io, contextlib as _cl
        _buf = _io.StringIO()
        try:
            if saved_reg is not None:
                mod.is_task_registered = lambda: True
            if saved_pids is not None:
                mod._gateway_pids = lambda: []
            with _cl.redirect_stdout(_buf):
                self._fn(Path("/h/gateway.cmd"), False, fx.get("detail") or "blocked detail")
            out = _buf.getvalue()
            return "skipped" if "skipped the Startup fallback" in out else "other"
        finally:
            if saved_reg is not None:
                mod.is_task_registered = saved_reg
            if saved_pids is not None:
                mod._gateway_pids = saved_pids

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
