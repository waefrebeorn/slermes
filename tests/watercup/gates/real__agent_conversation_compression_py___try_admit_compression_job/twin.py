"""twin for agent/conversation_compression.py:_try_admit_compression_job."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_compression.py"
    PY_FN = "_try_admit_compression_job"
    C_FN = "_try_admit_compression_job"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._compress_admitted_count
        try:
            mx = int(mod._COMPRESS_EXECUTOR_MAX_WORKERS)
            mod._compress_admitted_count = mx if fx.get("at_cap") else 0
            r = self._fn()
            return str(r)
        finally:
            mod._compress_admitted_count = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
