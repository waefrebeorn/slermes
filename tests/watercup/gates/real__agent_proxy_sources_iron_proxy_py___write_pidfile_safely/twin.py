"""twin for agent/proxy_sources/iron_proxy.py:_write_pidfile_safely."""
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
    PY_FN = "_write_pidfile_safely"
    C_FN = "_write_pidfile_safely"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        pidfile = Path(tempfile.mkdtemp()) / "iron-proxy.pid"
        try:
            r = self._fn(pidfile, int(fx.get("pid") or 4242))
            return "written" if pidfile.exists() else "returned" if r is None else "value"
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
