"""twin for agent/relay_runtime.py:_scope_op_executor."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_runtime.py"
    PY_FN = "_scope_op_executor"
    C_FN = "_scope_op_executor"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        lazy = mod._SCOPE_OP_EXECUTOR
        sentinel = object()
        saved = lazy._value
        try:
            lazy._value = sentinel
            r = self._fn()
            return "same" if r is sentinel else "other"
        finally:
            lazy._value = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
