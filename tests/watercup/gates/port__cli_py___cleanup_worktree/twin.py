"""twin for cli.py:_cleanup_worktree."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "_cleanup_worktree"
    C_FN = "_cleanup_worktree"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_awt = getattr(mod, "_active_worktree", None)
        try:
            if hasattr(mod, "_active_worktree"):
                mod._active_worktree = None
            r = self._fn(fx.get("info"))
            return "returned" if r is None else "value"
        finally:
            if hasattr(mod, "_active_worktree"):
                mod._active_worktree = saved_awt

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
