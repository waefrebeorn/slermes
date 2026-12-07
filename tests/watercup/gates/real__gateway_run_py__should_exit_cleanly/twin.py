"""twin for gateway/run.py:should_exit_cleanly."""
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
    PY_FN = "should_exit_cleanly"
    C_FN = "gw_approval_outcome_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        prop = vars(mod.GatewayRunner).get("should_exit_cleanly")
        return "1" if prop.fget(types.SimpleNamespace(_exit_cleanly=fx.get("value"))) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
