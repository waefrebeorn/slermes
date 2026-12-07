"""twin for agent/agent_runtime_helpers.py:extract_api_error_context."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/agent_runtime_helpers.py"
    PY_FN = "extract_api_error_context"
    C_FN = "extract_api_error_context"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        err = RuntimeError("x")
        err.body = fx.get("body") or {"error": {"code": "rate_limited", "message": "slow down"}}
        r = self._fn(err)
        return str(r.get("reason")) if isinstance(r, dict) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
