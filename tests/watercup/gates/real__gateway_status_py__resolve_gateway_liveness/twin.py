"""twin for gateway/status.py:resolve_gateway_liveness."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/status.py"
    PY_FN = "resolve_gateway_liveness"
    C_FN = "resolve_gateway_liveness"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        kw = {}
        if fx.get("pid_probe") is not None:
            kw["pid_probe"] = lambda *a, **k2: fx.get("pid_probe")
        if fx.get("runtime_reader") is not None:
            kw["runtime_reader"] = lambda *a, **k2: fx.get("runtime_reader")
        if fx.get("runtime_pid_probe") is not None:
            kw["runtime_pid_probe"] = lambda *a, **k2: fx.get("runtime_pid_probe")
        r = self._fn(**kw)
        return "%s|%s|%s" % (r.running, r.pid if r.pid is not None else "none", r.source or "none")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
