"""twin for gateway/platforms/helpers.py:split_at_paragraph_boundary."""
import json
import os
import sys
import tempfile
import threading
import time
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/helpers.py"
    PY_FN = "split_at_paragraph_boundary"
    C_FN = "split_at_paragraph_boundary"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn(fx.get("text") or "hi", fx.get("max_chars") or 100)
            return str(r[0]) if isinstance(r, tuple) else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
