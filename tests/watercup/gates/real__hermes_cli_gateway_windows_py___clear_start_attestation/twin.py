"""twin for hermes_cli/gateway_windows.py:_clear_start_attestation."""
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
    PY_FN = "_clear_start_attestation"
    C_FN = "_clear_start_attestation"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        marker = td / "attestation.json"
        marker.write_text("{}")
        mod = self._mod
        saved_path = getattr(mod, "_start_attestation_path", None)
        try:
            if saved_path is not None:
                mod._start_attestation_path = lambda home=None: marker
            self._fn(td)
            return str(marker.exists())
        finally:
            if saved_path is not None:
                mod._start_attestation_path = saved_path

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
