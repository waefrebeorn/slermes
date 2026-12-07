"""twin for gateway/run.py:hygiene_compaction_recovered."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "hygiene_compaction_recovered"
    C_FN = "*gw_hygiene_recovered_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod.compression_made_progress
        try:
            mod.compression_made_progress = lambda *a, **kw: bool(fx.get("progress"))
            r = self._fn(aborted=bool(fx.get("aborted")), rotated=bool(fx.get("rotated")), in_place=bool(fx.get("in_place")), msg_count=fx.get("msg_count") or 0, new_count=fx.get("new_count") or 0, approx_tokens=fx.get("approx_tokens") or 0, new_tokens=fx.get("new_tokens") or 0)
            return "1" if r else "0"
        finally:
            mod.compression_made_progress = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
