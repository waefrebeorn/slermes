"""twin for cron/scheduler.py:_merge_mcp_into_per_job_toolsets."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cron/scheduler.py"
    PY_FN = "_merge_mcp_into_per_job_toolsets"
    C_FN = "_merge_mcp_into_per_job_toolsets"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(list(fx.get("per_job") or []), fx.get("cfg") or {})
        return ",".join(str(x) for x in r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
