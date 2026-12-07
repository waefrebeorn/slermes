"""twin for hermes_cli/gateway.py:_print_gateway_process_mismatch."""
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
    PY_FN = "_print_gateway_process_mismatch"
    C_FN = "_print_gateway_process_mismatch"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import io as _io
        import contextlib as _cl
        _buf = _io.StringIO()
        saved = mod._launchd_unsupported_marker_exists
        try:
            mod._launchd_unsupported_marker_exists = lambda: bool(fx.get("launchd_unsupported"))
            snap = types.SimpleNamespace(has_process_service_mismatch=bool(fx.get("has_mismatch")), gateway_pids=list(fx.get("pids") or []))
            with _cl.redirect_stdout(_buf):
                self._fn(snap)
            out = _buf.getvalue().replace("hermes gateway stop", "slermes gateway stop")
            return "|".join(out.splitlines())
        finally:
            mod._launchd_unsupported_marker_exists = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
