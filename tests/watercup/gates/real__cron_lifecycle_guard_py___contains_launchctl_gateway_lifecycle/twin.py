"""twin for cron/lifecycle_guard.py:_contains_launchctl_gateway_lifecycle."""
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
    PY_FN = "_contains_launchctl_gateway_lifecycle"
    C_FN = "_contains_launchctl_gateway_lifecycle"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("normalized_text") or "launchctl kickstart gui/ai.hermes.gateway"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
