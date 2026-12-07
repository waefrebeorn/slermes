"""twin for tools/registry.py:get_cached_check_fn_result."""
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
    PY_FN = "get_cached_check_fn_result"
    C_FN = "get_cached_check_fn_result"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        def _probe():
            return True
        r = self._fn(_probe)
        return "None" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
