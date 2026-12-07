"""twin for tools/skill_usage.py:latest_activity_at."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/skill_usage.py"
    PY_FN = "latest_activity_at"
    C_FN = "latest_activity_at"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        record = fx.get("record") or {"last_used_at": "2026-01-01T00:00:00Z", "last_patched_at": "2026-06-01T00:00:00Z"}
        return str(self._fn(record))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
