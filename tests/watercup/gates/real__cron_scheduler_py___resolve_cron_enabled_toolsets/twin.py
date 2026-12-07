"""twin for cron/scheduler.py:_resolve_cron_enabled_toolsets."""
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
    PY_FN = "_resolve_cron_enabled_toolsets"
    C_FN = "_resolve_cron_enabled_toolsets"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_merge_mcp_into_per_job_toolsets", None)
        try:
            if saved is not None:
                mod._merge_mcp_into_per_job_toolsets = lambda per_job, cfg: list(per_job)
            r = self._fn(fx.get("job") or {}, fx.get("cfg") or {})
            return ",".join(str(x) for x in r)
        finally:
            if saved is not None:
                mod._merge_mcp_into_per_job_toolsets = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
