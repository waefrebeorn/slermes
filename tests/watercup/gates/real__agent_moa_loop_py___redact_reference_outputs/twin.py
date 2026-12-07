"""twin for agent/moa_loop.py:_redact_reference_outputs."""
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
    PY_FN = "_redact_reference_outputs"
    C_FN = "_redact_reference_outputs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("reference_outputs") or [("L", "hello", None)])
        return str(r[0][1]) if isinstance(r, list) and r else "empty"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
