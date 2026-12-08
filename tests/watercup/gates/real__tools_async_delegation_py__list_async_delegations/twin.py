"""twin for agent/subagents/background.py:list_async_delegations."""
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
    PY_MODULE = "agent/subagents/background.py"
    PY_FN = "list_async_delegations"
    C_FN = "list_async_delegations"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_records", None)
        try:
            mod._records = {}
            try:
                r = self._fn()
                return "count:%d" % len(r) if isinstance(r, list) else str(r)
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            mod._records = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
