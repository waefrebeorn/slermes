"""twin for agent/bedrock_adapter.py:recover_from_cache_point_rejection."""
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
    PY_FN = "recover_from_cache_point_rejection"
    C_FN = "recover_from_cache_point_rejection"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(RuntimeError(fx.get("message") or "no cachepoint here"), {})
        return "None" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
