"""twin for gateway/run.py:_message_timestamps_enabled."""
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
    PY_FN = "_message_timestamps_enabled"
    C_FN = "gw_message_timestamps_enabled"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return "1" if self._fn(fx.get("cfg")) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
