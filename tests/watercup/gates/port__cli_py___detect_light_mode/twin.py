"""twin for cli.py:_detect_light_mode."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "_detect_light_mode"
    C_FN = "_detect_light_mode"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_cache = getattr(mod, "_LIGHT_MODE_CACHE", None)
        try:
            mod._LIGHT_MODE_CACHE = True
            return str(self._fn())
        finally:
            mod._LIGHT_MODE_CACHE = saved_cache

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
