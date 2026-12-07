"""twin for gateway/run.py:_gateway_config_home."""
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
    PY_FN = "_gateway_config_home"
    C_FN = "gw_config_home_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_ov = mod.get_hermes_home_override
        saved_home = mod._hermes_home
        try:
            mod.get_hermes_home_override = lambda: fx.get("override") if fx.get("has_override") else None
            mod._hermes_home = Path(fx.get("home") or "")
            return str(self._fn())
        finally:
            mod.get_hermes_home_override = saved_ov
            mod._hermes_home = saved_home

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
