"""twin for tools/terminal_tool.py:_start_cleanup_thread."""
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
    PY_FN = "_start_cleanup_thread"
    C_FN = "_start_cleanup_thread"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_thread = getattr(mod, "_cleanup_thread", None)
        saved_lock = getattr(mod, "_env_lock", None)
        try:
            mod._cleanup_thread = types.SimpleNamespace(is_alive=lambda: True)
            if saved_lock is not None:
                mod._env_lock = threading.RLock()
            r = self._fn()
            return "returned" if r is None else "value"
        finally:
            mod._cleanup_thread = saved_thread
            if saved_lock is not None:
                mod._env_lock = saved_lock

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
