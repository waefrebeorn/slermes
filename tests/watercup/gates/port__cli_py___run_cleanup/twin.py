"""twin for cli.py:_run_cleanup."""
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
    PY_FN = "_run_cleanup"
    C_FN = "_run_cleanup"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_done = getattr(mod, "_cleanup_done", None)
        try:
            if hasattr(mod, "_cleanup_done"):
                mod._cleanup_done = True
            r = self._fn()
            return "returned" if r is None else "value"
        finally:
            if hasattr(mod, "_cleanup_done"):
                mod._cleanup_done = saved_done

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
