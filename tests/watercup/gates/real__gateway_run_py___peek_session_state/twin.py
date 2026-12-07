"""twin for gateway/run.py:_peek_session_state."""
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
    PY_FN = "_peek_session_state"
    C_FN = "gw_peek_state_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        R = object.__new__(mod.GatewayRunner)
        R.__dict__["_sessions"] = {}
        for i in range(int(fx.get("size") or 0)):
            R.__dict__["_sessions"]["k%d" % i] = object()
        r = R._peek_session_state("k1" if fx.get("found") else "nope")
        return ("found" if r is not None else "none") + "|%d" % len(R.__dict__["_sessions"])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
