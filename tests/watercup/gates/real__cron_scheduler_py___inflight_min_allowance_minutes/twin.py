"""twin for cron/scheduler.py:_inflight_min_allowance_minutes."""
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
    PY_FN = "_inflight_min_allowance_minutes"
    C_FN = "_inflight_min_allowance_minutes"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("hermes_cli.config")
        stub.load_config = lambda: fx.get("config") or {}
        saved_cfg = sys.modules.get("hermes_cli.config")
        saved_env = getattr(mod, "cron_env_setting", None)
        try:
            sys.modules["hermes_cli.config"] = stub
            if saved_env is not None:
                mod.cron_env_setting = lambda name: fx.get("env_raw") or ""
            if saved_env is not None:
                mod.load_config = stub.load_config
            return str(self._fn())
        finally:
            if saved_cfg is None:
                sys.modules.pop("hermes_cli.config", None)
            else:
                sys.modules["hermes_cli.config"] = saved_cfg
            if saved_env is not None:
                mod.cron_env_setting = saved_env

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
