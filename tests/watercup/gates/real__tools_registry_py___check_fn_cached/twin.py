"""twin for tools/registry.py:_check_fn_cached."""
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
    PY_FN = "_check_fn_cached"
    C_FN = "_check_fn_cached"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        calls = []
        def _fn():
            calls.append(1)
            return True
        r1 = self._fn(_fn)
        r2 = self._fn(_fn)
        return "%s|%s|%d" % (r1, r2, len(calls))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
