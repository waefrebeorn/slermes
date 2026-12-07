"""twin for tools/terminal_tool.py:_cleanup_thread_worker."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/terminal_tool.py"
    PY_FN = "_cleanup_thread_worker"
    C_FN = "_cleanup_thread_worker"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_running = getattr(mod, "_cleanup_running", None)
        try:
            mod._cleanup_running = False
            r = self._fn()
            return "returned" if r is None else "value"
        finally:
            mod._cleanup_running = saved_running

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
