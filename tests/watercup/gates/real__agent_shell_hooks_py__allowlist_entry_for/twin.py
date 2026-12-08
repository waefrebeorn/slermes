"""twin for agent/shell_hooks.py:allowlist_entry_for."""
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
    PY_FN = "allowlist_entry_for"
    C_FN = "allowlist_entry_for"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "load_allowlist", None)
        try:
            if saved is not None:
                mod.load_allowlist = lambda: {"approvals": []}
            return "None" if self._fn(fx.get("event") or "e", fx.get("command") or "c") is None else "value"
        finally:
            if saved is not None:
                mod.load_allowlist = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
