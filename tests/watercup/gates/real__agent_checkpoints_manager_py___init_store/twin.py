"""twin for agent/checkpoints/manager.py:_init_store."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/checkpoints/manager.py"
    PY_FN = "_init_store"
    C_FN = "_init_store"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        base = Path(tempfile.mkdtemp())
        store = base / "store"
        try:
            r = self._fn(store, str(base))
            return "None" if r is None else "value:%s" % str(r)[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
