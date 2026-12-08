"""twin for hermes_cli/windows_ssh_runtime.py:_nonce."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/windows_ssh_runtime.py"
    PY_FN = "_nonce"
    C_FN = "_nonce"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn(fx.get("value") or "0123456789abcdef")
            return str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
