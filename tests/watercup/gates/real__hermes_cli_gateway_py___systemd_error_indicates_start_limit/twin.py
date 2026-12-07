"""twin for hermes_cli/gateway.py:_systemd_error_indicates_start_limit."""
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
    PY_FN = "_systemd_error_indicates_start_limit"
    C_FN = "_systemd_error_indicates_start_limit"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import subprocess as _sp
        exc = _sp.CalledProcessError(1, ["systemctl"])
        for attr in ("stderr", "stdout", "output"):
            v = fx.get(attr)
            if v is not None:
                setattr(exc, attr, v.encode() if fx.get(attr + "_bytes") else v)
        return "1" if self._fn(exc) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
