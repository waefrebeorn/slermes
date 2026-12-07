"""twin for gateway/run.py:_sanitize_gateway_final_response."""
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
    PY_FN = "_sanitize_gateway_final_response"
    C_FN = "gw_sanitize_final_response"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        if fx.get("is_enum"):
            from gateway.config import Platform as _Platform
            plat = _Platform[(fx.get("platform") or "LOCAL").upper()]
        else:
            plat = fx.get("platform") or ""
        return self._fn(plat, fx.get("text") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
