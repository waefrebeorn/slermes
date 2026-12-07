"""twin for gateway/run.py:_get_executor."""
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
    PY_FN = "_get_executor"
    C_FN = "gw_active_profile_core"

    def call(self, inp, inputs, idx=0):
        mod = self._mod
        R = object.__new__(mod.GatewayRunner)
        e1 = R._get_executor()
        e2 = R._get_executor()
        out = type(e1).__name__ + "|stable" if e1 is e2 else type(e1).__name__ + "|unstable"
        try:
            R._shutdown_executor(0.0)
        except Exception:
            pass
        return out

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
