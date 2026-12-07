"""twin for agent/bedrock_adapter.py:cache_point_rejection_placement."""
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
    PY_FN = "cache_point_rejection_placement"
    C_FN = "cache_point_rejection_placement"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(RuntimeError(fx.get("message") or "no cachepoint here"))
        return str(r) if r else "None"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
