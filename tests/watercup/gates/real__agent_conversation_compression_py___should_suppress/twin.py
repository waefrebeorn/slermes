"""twin for agent/conversation_compression.py:_should_suppress."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_compression.py"
    PY_FN = "_should_suppress"
    C_FN = "_should_suppress"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod._CompressionActivityHeartbeat)
        obj._suppressed = False
        obj._commit_fence = types.SimpleNamespace(is_cancelled=bool(fx.get("cancelled"))) if fx.get("has_fence") else None
        return str(obj._should_suppress())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
