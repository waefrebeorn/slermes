"""twin for agent/conversation_compression.py:_get_compress_timeout_executor."""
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
    PY_FN = "_get_compress_timeout_executor"
    C_FN = "_get_compress_timeout_executor"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        sentinel = object()
        saved = mod._compress_timeout_executor
        try:
            mod._compress_timeout_executor = sentinel
            r = self._fn()
            return "same" if r is sentinel else "other"
        finally:
            mod._compress_timeout_executor = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
