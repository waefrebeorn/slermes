"""twin for agent/proxy_sources/iron_proxy.py:reload_proxy."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/proxy_sources/iron_proxy.py"
    PY_FN = "reload_proxy"
    C_FN = "reload_proxy"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_read_pid", None)
        try:
            if saved is not None:
                mod._read_pid = lambda: None
            try:
                r = self._fn()
                return "value:%s" % r
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved is not None:
                mod._read_pid = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
