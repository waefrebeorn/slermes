"""twin for gateway/platforms/base.py:gateway_trust_env."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "gateway_trust_env"
    C_FN = "gw_trust_env_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._config_section
        try:
            mod._config_section = lambda name: {"trust_env": fx.get("value")} if fx.get("has_value") else {}
            return "1" if self._fn() else "0"
        finally:
            mod._config_section = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
