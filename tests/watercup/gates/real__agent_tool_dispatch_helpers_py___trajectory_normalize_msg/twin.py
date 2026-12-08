"""twin for agent/tool_dispatch_helpers.py:_trajectory_normalize_msg."""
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
    PY_FN = "_trajectory_normalize_msg"
    C_FN = "_trajectory_normalize_msg"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("msg") or {})
        return "%s:%s" % (r.get("role"), r.get("content"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
