"""twin for agent/moa_loop.py:_extract_text."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/moa_loop.py"
    PY_FN = "_extract_text"
    C_FN = "_extract_text"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        response = types.SimpleNamespace(choices=[types.SimpleNamespace(message=types.SimpleNamespace(content=" hi "))])
        return str(self._fn(response))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
