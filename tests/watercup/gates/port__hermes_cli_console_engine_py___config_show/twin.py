"""twin for hermes_cli/console_engine.py:_config_show."""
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
    PY_MODULE = "hermes_cli/console_engine.py"
    PY_FN = "_config_show"
    C_FN = "_config_show"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _buf = io.StringIO()
        try:
            with contextlib.redirect_stdout(_buf):
                r = self._fn(object(), fx.get("args") or [])
            return _buf.getvalue().strip()[:60] or "value:%s" % type(r).__name__
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
