"""twin for gateway/run.py:_reconnect_backoff."""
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
    PY_FN = "_reconnect_backoff"
    C_FN = "gw_reconnect_backoff_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return "%s" % self._fn(fx.get("attempt") or 0)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
