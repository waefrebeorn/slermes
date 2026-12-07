"""twin for cron/lifecycle_guard.py:contains_gateway_lifecycle_command_or_referenced_script."""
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
    PY_FN = "contains_gateway_lifecycle_command_or_referenced_script"
    C_FN = "contains_gateway_lifecycle_command_or_referenced_script"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("command") or "echo hi", cwd=fx.get("cwd")))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
