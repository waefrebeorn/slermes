"""twin for agent/auxiliary_client.py:_normalize_main_runtime."""
import json
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_normalize_main_runtime"
    C_FN = "*auxc_normalize_main_runtime_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return json.dumps(self._fn(fx))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
