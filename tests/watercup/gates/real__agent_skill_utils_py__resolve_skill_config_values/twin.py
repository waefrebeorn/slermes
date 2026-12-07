"""twin for agent/skill_utils.py:resolve_skill_config_values."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/skill_utils.py"
    PY_FN = "resolve_skill_config_values"
    C_FN = "resolve_skill_config_values"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_load_raw_config", None)
        try:
            if saved is not None:
                mod._load_raw_config = lambda: {}
            r = self._fn(fx.get("config_vars") or [{"key": "k1", "default": "d1"}])
            return str(r.get("k1")) if isinstance(r, dict) else str(r)
        finally:
            if saved is not None:
                mod._load_raw_config = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
