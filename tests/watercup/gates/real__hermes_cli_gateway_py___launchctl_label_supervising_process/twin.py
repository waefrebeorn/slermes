"""twin for hermes_cli/gateway_launchd.py:_launchctl_label_supervising_process."""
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
    PY_FN = "_launchctl_label_supervising_process"
    C_FN = "_launchctl_label_supervising_process"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn(fx.get("label") or "x")
            return "None" if r is None else "value:%s" % type(r).__name__
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
