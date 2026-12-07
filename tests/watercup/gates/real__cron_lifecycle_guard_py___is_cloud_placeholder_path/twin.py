"""twin for cron/lifecycle_guard.py:_is_cloud_placeholder_path."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cron/lifecycle_guard.py"
    PY_FN = "_is_cloud_placeholder_path"
    C_FN = "_is_cloud_placeholder_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(Path(fx.get("path") or "x/Library/CloudStorage/y")))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
