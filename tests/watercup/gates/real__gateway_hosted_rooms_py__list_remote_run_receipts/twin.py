"""twin for gateway/hosted_rooms.py:list_remote_run_receipts."""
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
    PY_FN = "list_remote_run_receipts"
    C_FN = "list_remote_run_receipts"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_tx = getattr(mod, "_transaction", None)
        conn = types.SimpleNamespace(execute=lambda sql, params: types.SimpleNamespace(fetchall=lambda: []))
        try:
            if saved_tx is not None:
                mod._transaction = lambda db_path: contextlib.nullcontext(conn)
            r = self._fn(Path(tempfile.mkdtemp()) / "db.sqlite")
            return "count:%d" % len(r) if isinstance(r, list) else str(r)
        finally:
            if saved_tx is not None:
                mod._transaction = saved_tx

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
