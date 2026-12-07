"""twin for agent/proxy_sources/iron_proxy.py:iron_proxy_version."""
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
    PY_FN = "iron_proxy_version"
    C_FN = "iron_proxy_version"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_run = getattr(mod, "_run", None)
        def _boom(*a, **kw):
            raise OSError("no binary")
        try:
            if saved_run is not None:
                mod._run = _boom
            r = self._fn(Path("iron-proxy"))
            return str(r or "")
        finally:
            if saved_run is not None:
                mod._run = saved_run

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
