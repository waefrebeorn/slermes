"""twin for gateway/run.py:_telegramize_command_mentions."""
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
    PY_FN = "_telegramize_command_mentions"
    C_FN = "gw_telegramize_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        from gateway.config import Platform as _Platform
        plat = _Platform[(fx.get("platform") or "LOCAL").upper()] if fx.get("is_enum") else (fx.get("platform") or "")
        return self._fn(fx.get("text") or "", plat)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
