"""twin for gateway/platforms/base.py:_custom_unit_to_cp."""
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
    PY_FN = "_custom_unit_to_cp"
    C_FN = "gw_custom_unit_utf16_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        from gateway.platforms.base import utf16_len as _u16
        return "%d" % self._fn(fx.get("s") or "", int(fx.get("budget") or 0), _u16)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
