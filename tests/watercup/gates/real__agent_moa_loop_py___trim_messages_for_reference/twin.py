"""twin for agent/moa_loop.py:_trim_messages_for_reference."""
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
    PY_MODULE = "agent/moa_loop.py"
    PY_FN = "_trim_messages_for_reference"
    C_FN = "_trim_messages_for_reference"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn(fx.get("messages") or [], fx.get("slot") or {}, fx.get("runtime") or {})
            return "count:%d" % len(r) if isinstance(r, (set, frozenset, list, dict)) else "value:%s" % type(r).__name__
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
