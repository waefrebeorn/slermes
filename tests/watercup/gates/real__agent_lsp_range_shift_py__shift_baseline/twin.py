"""twin for agent/lsp/range_shift.py:shift_baseline."""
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
    PY_FN = "shift_baseline"
    C_FN = "shift_baseline"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        shift = self._mod.build_line_shift("a\nb", "a\nb")
        return str(self._fn(fx.get("baseline") or [], shift))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
