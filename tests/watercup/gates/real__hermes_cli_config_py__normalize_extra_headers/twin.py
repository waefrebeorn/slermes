"""twin for hermes_cli/config.py:normalize_extra_headers."""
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
    PY_FN = "normalize_extra_headers"
    C_FN = "normalize_extra_headers"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn(fx.get("headers") or {})
            return str(r)[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
