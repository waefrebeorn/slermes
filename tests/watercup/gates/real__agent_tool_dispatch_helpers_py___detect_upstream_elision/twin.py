"""twin for agent/tool_dispatch_helpers.py:_detect_upstream_elision."""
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
    PY_MODULE = "agent/tool_dispatch_helpers.py"
    PY_FN = "_detect_upstream_elision"
    C_FN = "_detect_upstream_elision"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn("x" * 1000 + "... 5 more items"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
