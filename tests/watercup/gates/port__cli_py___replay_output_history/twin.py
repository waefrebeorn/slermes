"""twin for cli.py:_replay_output_history."""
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
    PY_FN = "_replay_output_history"
    C_FN = "_replay_output_history"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_en = getattr(mod, "_OUTPUT_HISTORY_ENABLED", None)
        try:
            if hasattr(mod, "_OUTPUT_HISTORY_ENABLED"):
                mod._OUTPUT_HISTORY_ENABLED = False
            r = self._fn()
            return "returned" if r is None else "value"
        finally:
            if hasattr(mod, "_OUTPUT_HISTORY_ENABLED"):
                mod._OUTPUT_HISTORY_ENABLED = saved_en

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
