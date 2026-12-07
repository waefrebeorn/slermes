"""twin for gateway/status.py:read_runtime_status."""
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
    PY_FN = "read_runtime_status"
    C_FN = "read_runtime_status"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tempfile
        td = Path(tempfile.mkdtemp())
        p = td / "gateway_state.json"
        if fx.get("gateway_state"):
            p.write_text(json.dumps({"gateway_state": fx.get("gateway_state"), "pid": 4242}))
        r = self._fn(p)
        if not isinstance(r, dict):
            return "none"
        return str(r.get("gateway_state") or "none")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
