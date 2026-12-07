"""twin for agent/proxy_sources/iron_proxy.py:start_proxy."""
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
    PY_FN = "start_proxy"
    C_FN = "start_proxy"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {}
        for _n in ("_read_pid", "find_iron_proxy"):
            if hasattr(mod, _n):
                saved[_n] = getattr(mod, _n)
        try:
            if "_read_pid" in saved:
                mod._read_pid = lambda: None
            if "find_iron_proxy" in saved:
                mod.find_iron_proxy = lambda install_if_missing=True: None
            try:
                r = self._fn(install_if_missing=False)
                return "value:%s" % type(r).__name__
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            for _n, _v in saved.items():
                setattr(mod, _n, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
