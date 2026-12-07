"""twin for hermes_cli/gateway_windows.py:check_start_attestation."""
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
    PY_FN = "check_start_attestation"
    C_FN = "check_start_attestation"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_read = getattr(mod, "_read_start_attestation", None)
        try:
            if saved_read is not None:
                mod._read_start_attestation = lambda *a, **kw: None
            r = self._fn([])
            return "None" if r is None else "warn"
        finally:
            if saved_read is not None:
                mod._read_start_attestation = saved_read

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
