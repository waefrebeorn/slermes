"""twin for cron/scheduler.py:_cron_inactivity_seconds."""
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
    PY_FN = "_cron_inactivity_seconds"
    C_FN = "_cron_inactivity_seconds"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "cron_env_setting", None)
        try:
            if saved is not None:
                mod.cron_env_setting = lambda name: fx.get("raw") or ""
            return str(self._fn())
        finally:
            if saved is not None:
                mod.cron_env_setting = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
