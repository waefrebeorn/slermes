"""twin for agent/subagents/background.py:_prune_completed_locked."""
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
    PY_MODULE = "agent/subagents/background.py"
    PY_FN = "_prune_completed_locked"
    C_FN = "_prune_completed_locked"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_records", None)
        try:
            mod._records = {}
            r = self._fn()
            return "returned" if r is None else "value"
        finally:
            mod._records = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
