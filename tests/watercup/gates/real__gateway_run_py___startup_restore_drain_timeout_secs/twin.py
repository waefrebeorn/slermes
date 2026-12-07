"""twin for gateway/run.py:_startup_restore_drain_timeout_secs."""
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
    PY_FN = "_startup_restore_drain_timeout_secs"
    C_FN = "gw_float_env"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = os.environ.pop("HERMES_STARTUP_RESTORE_DRAIN_TIMEOUT", None)
        try:
            if fx.get("set"):
                os.environ["HERMES_STARTUP_RESTORE_DRAIN_TIMEOUT"] = fx.get("raw") or ""
            return "%g" % self._fn()
        finally:
            if saved is None:
                os.environ.pop("HERMES_STARTUP_RESTORE_DRAIN_TIMEOUT", None)
            else:
                os.environ["HERMES_STARTUP_RESTORE_DRAIN_TIMEOUT"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
