"""twin for gateway/status.py:derive_gateway_busy."""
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
    PY_FN = "derive_gateway_busy"
    C_FN = "derive_gateway_busy"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(gateway_running=bool(fx.get("gateway_running")), gateway_state=fx.get("gateway_state"), active_agents=fx.get("active_agents"))
        return "1" if r else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
