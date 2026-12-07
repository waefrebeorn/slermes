"""twin for gateway/run.py:_sessions_map."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_sessions_map"
    C_FN = "gw_sessions_map_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        R = object.__new__(mod.GatewayRunner)
        if fx.get("has"):
            R.__dict__["_sessions"] = {("k%d" % i): object() for i in range(int(fx.get("size") or 0))}
        m1 = R._sessions_map()
        stable = m1 is R._sessions_map()
        return ("existing" if fx.get("has") else "created") + "|%d" % len(m1) if stable else "unstable"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
