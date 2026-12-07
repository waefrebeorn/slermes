"""twin for gateway/run.py:_session_state."""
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
    PY_FN = "_session_state"
    C_FN = "gw_session_state_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        R = object.__new__(mod.GatewayRunner)
        R.__dict__["_sessions"] = {}
        if fx.get("exists"):
            R.__dict__["_sessions"]["k1"] = object()
        before = R._sessions_map().get("k1")
        st = R._session_state("k1")
        return "existing" if st is before and before is not None else "created"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
