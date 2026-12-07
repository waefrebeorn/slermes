"""twin for hermes_cli/gateway_launchd.py:_write_launchd_unsupported_marker."""
import json
import os
import subprocess
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway_launchd.py"
    PY_FN = "_write_launchd_unsupported_marker"
    C_FN = "_write_launchd_unsupported_marker"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _td = tempfile.mkdtemp()
        _target = Path(_td) / "marker"
        mod = self._mod
        saved = getattr(mod, "_launchd_unsupported_marker_path", None)
        try:
            if saved is not None:
                mod._launchd_unsupported_marker_path = lambda: _target
            r = self._fn()
            return "returned" if r is None else "value"
        finally:
            if saved is not None:
                mod._launchd_unsupported_marker_path = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
