"""twin for gateway/platforms/base.py:_truncate_preview."""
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
    PY_FN = "_truncate_preview"
    C_FN = "gw_truncate_preview_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        return mod.BasePlatformAdapter._truncate_preview(fx.get("text") or "", int(fx.get("budget") or 0), fx.get("suffix") or "...")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
