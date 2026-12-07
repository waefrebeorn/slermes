"""twin for agent/bedrock_adapter.py:strip_cache_points."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/bedrock_adapter.py"
    PY_FN = "strip_cache_points"
    C_FN = "strip_cache_points"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        kwargs = fx.get("kwargs") or {}
        r = self._fn(kwargs, fx.get("placement") or "tools")
        return "same" if r is kwargs else "changed"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
