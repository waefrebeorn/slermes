"""twin for gateway/hosted_rooms.py:_migrate_remote_run_schema."""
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
    PY_FN = "_migrate_remote_run_schema"
    C_FN = "_migrate_remote_run_schema"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_cols = getattr(mod, "table_columns", None)
        saved_cur = getattr(mod, "_remote_run_schema_current", None)
        try:
            if saved_cols is not None:
                mod.table_columns = lambda conn, table: set()
            if saved_cur is not None:
                mod._remote_run_schema_current = lambda conn, cols: True
            r = self._fn(types.SimpleNamespace(execute=lambda *a, **kw: None))
            return "returned" if r is None else "value"
        finally:
            if saved_cols is not None:
                mod.table_columns = saved_cols
            if saved_cur is not None:
                mod._remote_run_schema_current = saved_cur

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
