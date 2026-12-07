"""twin for hermes_cli/plugins_cmd.py:_scan_level."""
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
    PY_MODULE = "hermes_cli/plugins_cmd.py"
    PY_FN = "_scan_level"
    C_FN = "_scan_level"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        seen = {}
        r = self._fn(Path(tempfile.mkdtemp()), "user", set(), "", 0, seen)
        return "returned:%d" % len(seen) if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
