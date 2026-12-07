"""twin for gateway/platforms/base.py:_strip_media_directives."""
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
    PY_FN = "_strip_media_directives"
    C_FN = "gw_strip_media_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod.validate_media_delivery_path
        try:
            mod.validate_media_delivery_path = lambda p, session_key="": ("SAFE" if fx.get("extensionless_valid") else None)
            return self._fn(fx.get("text") or "")
        finally:
            mod.validate_media_delivery_path = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
