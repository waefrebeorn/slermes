"""twin for agent/proxy_sources/iron_proxy.py:_tail_log."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/proxy_sources/iron_proxy.py"
    PY_FN = "_tail_log"
    C_FN = "_tail_log"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        missing = Path(tempfile.mkdtemp()) / "nope.log"
        return str(self._fn(missing))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
