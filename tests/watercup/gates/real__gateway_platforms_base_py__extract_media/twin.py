"""twin for gateway/platforms/base.py:extract_media."""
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
    PY_FN = "extract_media"
    C_FN = "gw_extract_media_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        r = mod.BasePlatformAdapter.extract_media(fx.get("content") or "")
        return ";".join("%s|%d" % (p, 1 if v else 0) for p, v in r[0]) + "|" + r[1]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
