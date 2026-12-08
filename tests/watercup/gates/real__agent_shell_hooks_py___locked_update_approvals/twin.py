"""twin for agent/shell_hooks.py:_locked_update_approvals."""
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
    PY_MODULE = "agent/shell_hooks.py"
    PY_FN = "_locked_update_approvals"
    C_FN = "_locked_update_approvals"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _td = tempfile.mkdtemp()
        _target = Path(_td) / "allowlist.json"
        mod = self._mod
        saved_p = getattr(mod, "allowlist_path", None)
        saved_l = getattr(mod, "load_allowlist", None)
        try:
            if saved_p is not None:
                mod.allowlist_path = lambda: _target
            if saved_l is not None:
                mod.load_allowlist = lambda: {}
            try:
                with self._fn() as data:
                    return "count:%d" % len(data) if isinstance(data, dict) else "value"
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved_p is not None:
                mod.allowlist_path = saved_p
            if saved_l is not None:
                mod.load_allowlist = saved_l

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
