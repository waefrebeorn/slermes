"""twin for gateway/platforms/base.py:_log_safe_path."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base_log_safety.py"
    PY_FN = "_log_safe_path"
    C_FN = "gw_log_safe_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return self._fn(fx.get("path") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
