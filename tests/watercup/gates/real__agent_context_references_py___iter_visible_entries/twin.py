"""twin for agent/context_references.py:_iter_visible_entries."""
import asyncio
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
    PY_MODULE = "agent/context_references.py"
    PY_FN = "_iter_visible_entries"
    C_FN = "_iter_visible_entries"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _td = Path(tempfile.mkdtemp())
        try:
            r = self._fn(_td, _td, fx.get("limit") or 10)
            return "count:%d" % len(r) if isinstance(r, list) else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
