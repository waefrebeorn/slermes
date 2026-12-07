"""twin for speech/wake_word/listener.py:check_wake_word_requirements."""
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
    PY_FN = "check_wake_word_requirements"
    C_FN = "check_wake_word_requirements"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn(fx.get("cfg") or {"provider": "bogus"}, supported=lambda f: False)
            return "ready:%s" % r.get("ready") if isinstance(r, dict) else str(r)[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
