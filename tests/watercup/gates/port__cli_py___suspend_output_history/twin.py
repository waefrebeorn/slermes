"""twin for cli.py:_suspend_output_history."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "_suspend_output_history"
    C_FN = "_suspend_output_history"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        with self._fn():
            inside = getattr(mod, "_OUTPUT_HISTORY_SUPPRESSED", "?")
        return "%s|%s" % (inside, getattr(mod, "_OUTPUT_HISTORY_SUPPRESSED", "?"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
