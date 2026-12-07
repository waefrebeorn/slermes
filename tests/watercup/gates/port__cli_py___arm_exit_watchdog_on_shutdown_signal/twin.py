"""twin for cli.py:_arm_exit_watchdog_on_shutdown_signal."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "_arm_exit_watchdog_on_shutdown_signal"
    C_FN = "_arm_exit_watchdog_on_shutdown_signal"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            self._fn()
            self._fn()
            return "returned"
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
