"""twin for hermes_cli/gateway_windows.py:_confirm_gateway_stable."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway_windows.py"
    PY_FN = "_confirm_gateway_stable"
    C_FN = "_confirm_gateway_stable"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(list(fx.get("initial") or []), float(fx.get("confirm_s") or 0), 0.01)
        return ",".join(str(x) for x in r) if r else "empty"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
