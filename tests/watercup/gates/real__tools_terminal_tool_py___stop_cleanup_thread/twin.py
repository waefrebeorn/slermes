"""twin for tools/terminal_tool.py:_stop_cleanup_thread."""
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
    PY_MODULE = "tools/terminal_tool.py"
    PY_FN = "_stop_cleanup_thread"
    C_FN = "_stop_cleanup_thread"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_thread = getattr(mod, "_cleanup_thread", None)
        saved_running = getattr(mod, "_cleanup_running", None)
        try:
            mod._cleanup_thread = None
            r = self._fn()
            return "returned:%s" % mod._cleanup_running
        finally:
            mod._cleanup_thread = saved_thread
            mod._cleanup_running = saved_running

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
