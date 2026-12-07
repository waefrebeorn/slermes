"""twin for gateway/run.py:_non_conversational_metadata."""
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
    PY_FN = "_non_conversational_metadata"
    C_FN = "gw_non_conversational_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        if fx.get("is_enum"):
            from gateway.config import Platform as _Platform
            plat = _Platform[fx.get("platform") or "LOCAL"]
        else:
            plat = fx.get("platform")
        r = self._fn(fx.get("metadata"), platform=plat)
        return "none" if r is None else json.dumps(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
