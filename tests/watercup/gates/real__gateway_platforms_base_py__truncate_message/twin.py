"""twin for gateway/platforms/base.py:truncate_message."""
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
    PY_FN = "truncate_message"
    C_FN = "w19_basechunki_b0f787_chunk_markdown_message"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        return "|".join(mod.BasePlatformAdapter.truncate_message(fx.get("content") or "", int(fx.get("max") or 4096)))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
