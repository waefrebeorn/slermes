"""twin for gateway/run.py:_auto_continue_freshness_window."""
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
    PY_FN = "_auto_continue_freshness_window"
    C_FN = "gw_freshness_env_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = os.environ.pop("HERMES_AUTO_CONTINUE_FRESHNESS", None)
        try:
            if fx.get("set"):
                os.environ["HERMES_AUTO_CONTINUE_FRESHNESS"] = fx.get("raw") or ""
            return "%g" % self._fn()
        finally:
            if saved is None:
                os.environ.pop("HERMES_AUTO_CONTINUE_FRESHNESS", None)
            else:
                os.environ["HERMES_AUTO_CONTINUE_FRESHNESS"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
