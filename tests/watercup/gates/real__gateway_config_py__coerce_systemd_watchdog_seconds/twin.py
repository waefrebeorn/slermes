"""twin for gateway/config.py:coerce_systemd_watchdog_seconds."""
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
    PY_FN = "coerce_systemd_watchdog_seconds"
    C_FN = "coerce_systemd_watchdog_seconds"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("value") if "value" in fx else None))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
