"""twin for tools/terminal_tool.py:_atexit_cleanup."""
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
    PY_FN = "_atexit_cleanup"
    C_FN = "_atexit_cleanup"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {}
        if hasattr(mod, "_stop_cleanup_thread"):
            saved["_stop_cleanup_thread"] = getattr(mod, "_stop_cleanup_thread")
        if hasattr(mod, "cleanup_all_environments"):
            saved["cleanup_all_environments"] = getattr(mod, "cleanup_all_environments")
        try:
            if "_stop_cleanup_thread" in saved:
                mod._stop_cleanup_thread = lambda: None
            if "cleanup_all_environments" in saved:
                mod.cleanup_all_environments = lambda: None
            mod._active_environments = {}
            r = self._fn()
            return "returned" if r is None else "value"
        finally:
            for _n, _v in saved.items():
                setattr(mod, _n, _v)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
