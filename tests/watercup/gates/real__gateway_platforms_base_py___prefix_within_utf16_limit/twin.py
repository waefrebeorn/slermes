"""twin for gateway/platforms/base.py:_prefix_within_utf16_limit."""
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
    PY_FN = "_prefix_within_utf16_limit"
    C_FN = "gw_prefix_utf16_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return self._fn(fx.get("s") or "", int(fx.get("limit") or 0))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
