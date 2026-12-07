"""twin for hermes_cli/gateway_windows.py:_print_start_attestation_warning."""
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
    PY_FN = "_print_start_attestation_warning"
    C_FN = "_print_start_attestation_warning"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_check = getattr(mod, "check_start_attestation", None)
        import io as _io, contextlib as _cl
        _buf = _io.StringIO()
        try:
            if saved_check is not None:
                mod.check_start_attestation = lambda *a, **kw: fx.get("warning")
            with _cl.redirect_stdout(_buf):
                self._fn()
            return _buf.getvalue().strip() or "silent"
        finally:
            if saved_check is not None:
                mod.check_start_attestation = saved_check

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
