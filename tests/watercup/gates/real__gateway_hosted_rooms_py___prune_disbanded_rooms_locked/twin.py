"""twin for gateway/hosted_rooms.py:_prune_disbanded_rooms_locked."""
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
    PY_FN = "_prune_disbanded_rooms_locked"
    C_FN = "_prune_disbanded_rooms_locked"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_ids = getattr(mod, "_room_ids", None)
        conn = types.SimpleNamespace(execute=lambda *a, **kw: types.SimpleNamespace(fetchall=lambda: []))
        try:
            if saved_ids is not None:
                mod._room_ids = lambda conn, sql, params=(): set()
            r = self._fn(conn, now=None)
            return "count:%s" % r
        finally:
            if saved_ids is not None:
                mod._room_ids = saved_ids

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
