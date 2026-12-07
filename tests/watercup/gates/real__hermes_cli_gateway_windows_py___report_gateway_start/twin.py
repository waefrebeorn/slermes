"""twin for hermes_cli/gateway_windows.py:_report_gateway_start."""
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
    PY_FN = "_report_gateway_start"
    C_FN = "_report_gateway_start"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_wait = getattr(mod, "_wait_for_gateway_ready", None)
        saved_write = getattr(mod, "_write_start_attestation", None)
        import io as _io, contextlib as _cl
        _buf = _io.StringIO()
        try:
            if saved_wait is not None:
                mod._wait_for_gateway_ready = lambda *a, **kw: list(fx.get("pids") or [])
            if saved_write is not None:
                mod._write_start_attestation = lambda *a, **kw: None
            with _cl.redirect_stdout(_buf):
                self._fn(fx.get("via") or "spawn")
            out = _buf.getvalue()
            return "started" if "Gateway started via" in out else "failed"
        finally:
            if saved_wait is not None:
                mod._wait_for_gateway_ready = saved_wait
            if saved_write is not None:
                mod._write_start_attestation = saved_write

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
