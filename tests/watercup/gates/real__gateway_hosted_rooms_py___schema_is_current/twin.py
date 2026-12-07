"""twin for gateway/hosted_rooms.py:_schema_is_current."""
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
    PY_FN = "_schema_is_current"
    C_FN = "_schema_is_current"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_cols = getattr(mod, "table_columns", None)
        try:
            if saved_cols is not None:
                mod.table_columns = lambda conn, table: set()
            return str(self._fn(types.SimpleNamespace(execute=lambda *a, **kw: types.SimpleNamespace(fetchone=lambda: None))))
        finally:
            if saved_cols is not None:
                mod.table_columns = saved_cols

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
