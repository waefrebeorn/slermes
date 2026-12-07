"""twin for hermes_cli/gateway_launchd.py:_timestamped_stderr_gateway_command."""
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
    PY_FN = "_timestamped_stderr_gateway_command"
    C_FN = "_timestamped_stderr_gateway_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn(Path(fx.get("error_log") or "e.log"))
            return Path(str(r[0])).name if isinstance(r, list) and r else str(r)[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
