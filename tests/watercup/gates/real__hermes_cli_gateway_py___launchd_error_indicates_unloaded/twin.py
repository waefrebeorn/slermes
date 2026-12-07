"""twin for hermes_cli/gateway_launchd.py:_launchd_error_indicates_unloaded."""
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
    PY_FN = "_launchd_error_indicates_unloaded"
    C_FN = "_launchd_error_indicates_unloaded"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(subprocess.CalledProcessError(fx.get("returncode") or 1, "x")))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
