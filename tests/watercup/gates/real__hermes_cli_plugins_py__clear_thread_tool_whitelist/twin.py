"""twin for hermes_cli/plugins.py:clear_thread_tool_whitelist."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins.py"
    PY_FN = "clear_thread_tool_whitelist"
    C_FN = "clear_thread_tool_whitelist"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        wl = getattr(mod, "_thread_tool_whitelist")
        saved = getattr(wl, "allowed", None)
        try:
            wl.allowed = {"mytool"}
            self._fn()
            return "None" if wl.allowed is None else "kept"
        finally:
            wl.allowed = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
