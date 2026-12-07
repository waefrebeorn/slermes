"""twin for gateway/run.py:_hygiene_compression_timeout_message."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_hygiene_compression_timeout_message"
    C_FN = "gw_hygiene_timeout_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return self._fn(total_exhausted=bool(fx.get("total")), elapsed=1.0, idle_timeout=2.0, progress_observed=False)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
