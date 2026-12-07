"""twin for hermes_cli/gateway.py:_format_gateway_pids."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_format_gateway_pids"
    C_FN = "_format_gateway_pids"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        limit = fx.get("limit", 3)
        return self._fn(list(fx.get("pids") or []), limit=limit)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
