"""twin for agent/credential_pool.py:get_pool_strategy."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/credential_pool.py"
    PY_FN = "get_pool_strategy"
    C_FN = "get_pool_strategy"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._load_config_safe
        try:
            mod._load_config_safe = lambda: fx.get("config")
            return str(self._fn(fx.get("provider") or "anthropic"))
        finally:
            mod._load_config_safe = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
