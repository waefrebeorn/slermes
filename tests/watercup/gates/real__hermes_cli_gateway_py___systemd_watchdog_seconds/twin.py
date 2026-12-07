"""twin for hermes_cli/gateway.py:_systemd_watchdog_seconds."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_systemd_watchdog_seconds"
    C_FN = "_systemd_watchdog_seconds"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_cfg = mod.load_gateway_config
        saved_coerce = mod.coerce_systemd_watchdog_seconds
        try:
            mod.load_gateway_config = lambda: types.SimpleNamespace(systemd_watchdog_seconds=fx.get("raw"))
            mod.coerce_systemd_watchdog_seconds = lambda v: fx.get("coerced")
            return str(self._fn())
        finally:
            mod.load_gateway_config = saved_cfg
            mod.coerce_systemd_watchdog_seconds = saved_coerce

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
