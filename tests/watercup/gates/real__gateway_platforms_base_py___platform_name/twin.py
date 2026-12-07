"""twin for gateway/platforms/base.py:_platform_name."""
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
    PY_FN = "_platform_name"
    C_FN = "gw_platform_name_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        if fx.get("is_enum"):
            from gateway.config import Platform as _Platform
            return self._fn(_Platform[(fx.get("platform") or "LOCAL").upper()])
        return self._fn(fx.get("platform"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
