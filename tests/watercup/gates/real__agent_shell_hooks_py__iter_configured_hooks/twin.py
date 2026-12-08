"""twin for agent/shell_hooks.py:iter_configured_hooks."""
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
    PY_FN = "iter_configured_hooks"
    C_FN = "iter_configured_hooks"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = list(self._fn())
            return "count:%d" % len(r) if isinstance(r, list) else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
