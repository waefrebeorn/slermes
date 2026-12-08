"""twin for agent/lsp/range_shift.py:build_line_shift."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/lsp/range_shift.py"
    PY_FN = "build_line_shift"
    C_FN = "build_line_shift"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        shift = self._fn(fx.get("pre") or "", fx.get("post") or "")
        return str(shift(fx.get("line") or 0))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
