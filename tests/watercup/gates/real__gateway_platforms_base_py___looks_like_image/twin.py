"""twin for gateway/platforms/base.py:_looks_like_image."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base_image_sniff.py"
    PY_FN = "_looks_like_image"
    C_FN = "gw_looks_image_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return "1" if self._fn(bytes.fromhex(fx.get("data_hex") or "")) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
