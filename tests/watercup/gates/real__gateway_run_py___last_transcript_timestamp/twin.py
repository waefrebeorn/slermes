"""twin for gateway/run.py:_last_transcript_timestamp."""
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
    PY_FN = "_last_transcript_timestamp"
    C_FN = "*gw_last_transcript_ts_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("history"))
        if r is None:
            return "none"
        if isinstance(r, bool):
            return "True" if r else "False"
        return "%g" % r if isinstance(r, (int, float)) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
