"""twin for gateway/config.py:_getenv."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/config.py"
    PY_FN = "_getenv"
    C_FN = "_getenv"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        os.environ["X_TEST_GW"] = "v"
        try:
            r = self._fn(fx.get("name") or "X_TEST_GW", fx.get("default") or "")
            return "None" if r is None else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
