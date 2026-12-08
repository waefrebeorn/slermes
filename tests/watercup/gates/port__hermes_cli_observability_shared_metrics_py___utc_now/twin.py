"""twin for hermes_cli/observability/shared_metrics.py:_utc_now."""
import json
import os
import sqlite3
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/observability/shared_metrics.py"
    PY_FN = "_utc_now"
    C_FN = "_utc_now"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn()
        return "%s:%s" % (type(r).__name__, r.tzinfo is not None)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
