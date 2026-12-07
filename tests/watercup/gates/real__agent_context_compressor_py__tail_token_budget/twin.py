"""twin for agent/context_compressor.py:tail_token_budget."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "tail_token_budget"
    C_FN = "tail_token_budget"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ContextCompressor)
        obj._tail_token_budget = fx.get("value")
        return str(obj.tail_token_budget)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
