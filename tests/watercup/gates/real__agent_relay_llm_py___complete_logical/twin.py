"""twin for agent/relay_llm.py:_complete_logical."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_llm.py"
    PY_FN = "_complete_logical"
    C_FN = "_complete_logical"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(None, outcome="ok")
        return "returned" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
