"""twin for gateway/platforms/base.py:_resolve_media_ext."""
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
    PY_FN = "_resolve_media_ext"
    C_FN = "gw_resolve_media_ext"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return self._fn(fx.get("filename") or "", fx.get("mime") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
