"""twin for speech/wake_word/listener.py:_build_engine."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "speech/wake_word/listener.py"
    PY_FN = "_build_engine"
    C_FN = "_build_engine"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn(fx.get("cfg") or {"provider": "bogus-provider"})
            return "ok:%s" % type(r).__name__
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
