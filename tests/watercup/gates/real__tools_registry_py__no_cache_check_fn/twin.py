"""twin for tools/registry.py:no_cache_check_fn."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/registry.py"
    PY_FN = "no_cache_check_fn"
    C_FN = "no_cache_check_fn"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        def _f():
            return True
        r = self._fn(_f)
        return "marked" if r is _f or getattr(r, "__wrapped__", None) is _f or r() is True else "other"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
