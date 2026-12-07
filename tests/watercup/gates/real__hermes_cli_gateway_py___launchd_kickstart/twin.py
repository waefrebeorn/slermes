"""twin for hermes_cli/gateway_launchd.py:_launchd_kickstart."""
import json
import os
import subprocess
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway_launchd.py"
    PY_FN = "_launchd_kickstart"
    C_FN = "_launchd_kickstart"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn(fx.get("label") or "x", fx.get("domain") or "gui/501")
            return "returned" if r is None else "value"
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
