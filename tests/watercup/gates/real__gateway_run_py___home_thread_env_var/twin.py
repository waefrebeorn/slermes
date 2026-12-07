"""twin for gateway/run.py:_home_thread_env_var."""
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
    PY_FN = "_home_thread_env_var"
    C_FN = "gw_home_target_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import cron.scheduler_delivery as _sd
        saved = _sd._resolve_home_env_var
        try:
            _sd._resolve_home_env_var = lambda name: fx.get("plugin")
            return self._fn(fx.get("platform") or "")
        finally:
            _sd._resolve_home_env_var = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
