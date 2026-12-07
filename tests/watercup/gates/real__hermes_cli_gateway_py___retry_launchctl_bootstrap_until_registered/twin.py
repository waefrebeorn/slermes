"""twin for hermes_cli/gateway_launchd.py:_retry_launchctl_bootstrap_until_registered."""
import contextlib
import io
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
    PY_FN = "_retry_launchctl_bootstrap_until_registered"
    C_FN = "_retry_launchctl_bootstrap_until_registered"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_b = getattr(mod, "_launchctl_bootstrap", None)
        saved_s = getattr(mod, "_launchctl_label_supervising_process", None)
        try:
            if saved_b is not None:
                mod._launchctl_bootstrap = lambda *a, **kw: None
            if saved_s is not None:
                mod._launchctl_label_supervising_process = lambda *a, **kw: True
            try:
                r = self._fn("gui/501", "x.plist", "lbl", deadline=60)
                return str(r)
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved_b is not None:
                mod._launchctl_bootstrap = saved_b
            if saved_s is not None:
                mod._launchctl_label_supervising_process = saved_s

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
