"""twin for gateway/run.py:_preserve_queued_followup_history_offset."""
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
    PY_FN = "_preserve_queued_followup_history_offset"
    C_FN = "*gw_preserve_offset_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return json.dumps(self._fn(fx.get("current"), fx.get("followup")))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
