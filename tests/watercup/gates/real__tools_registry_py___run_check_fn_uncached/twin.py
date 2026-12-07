"""twin for tools/registry.py:_run_check_fn_uncached."""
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
    PY_FN = "_run_check_fn_uncached"
    C_FN = "_run_check_fn_uncached"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        def _boom():
            raise RuntimeError("boom")
        return str(self._fn(_boom))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
