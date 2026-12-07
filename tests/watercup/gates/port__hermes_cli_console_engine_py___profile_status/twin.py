"""twin for hermes_cli/console_engine.py:_profile_status."""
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
    PY_FN = "_profile_status"
    C_FN = "_profile_status"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_dispatch", None)
        try:
            if saved is not None:
                mod._dispatch = lambda *a, **kw: "profile-out"
            try:
                r = self._fn(object(), fx.get("args") or [])
                return str(r)[:60]
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved is not None:
                mod._dispatch = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
