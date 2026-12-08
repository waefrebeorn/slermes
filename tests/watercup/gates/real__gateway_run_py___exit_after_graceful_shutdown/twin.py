"""twin for gateway/run.py:_exit_after_graceful_shutdown."""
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
    PY_MODULE = "gateway/run.py"
    PY_FN = "_exit_after_graceful_shutdown"
    C_FN = "_exit_after_graceful_shutdown"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_os = getattr(mod, "os", None)
        calls = []
        try:
            if saved_os is not None:
                mod.os = types.SimpleNamespace(_exit=lambda code: calls.append(code))
            try:
                r = self._fn(fx.get("exit_code") or 0)
                return "count:%d" % len(calls)
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved_os is not None:
                mod.os = saved_os

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
