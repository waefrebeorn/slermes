"""twin for hermes_cli/config.py:managed_error."""
import contextlib
import io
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
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "managed_error"
    C_FN = "managed_error"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _buf = io.StringIO()
        try:
            with contextlib.redirect_stderr(_buf):
                r = self._fn(fx.get("action") or "modify configuration")
            return _buf.getvalue().strip()[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
