"""twin for gateway/hosted_rooms.py:_connect."""
import contextlib
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from functools import partial
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/hosted_rooms.py"
    PY_FN = "_connect"
    C_FN = "_connect"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        saved = getattr(mod, "connect", None)
        try:
            if saved is not None:
                mod.connect = lambda path, **kw: calls.append(path) or "conn"
            r = self._fn(Path(tempfile.mkdtemp()) / "db.sqlite")
            return "connected" if r == "conn" else str(r)
        finally:
            if saved is not None:
                mod.connect = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
