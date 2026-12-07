"""twin for agent/context_compressor.py:user_originated_turn_view."""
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
    PY_FN = "user_originated_turn_view"
    C_FN = "user_originated_turn_view"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        msg = {"role": fx.get("role"), "content": fx.get("content")}
        r = self._fn(msg)
        return "None" if r is None else "view"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
