"""twin for gateway/hosted_rooms.py:_initialize_schema."""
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
    PY_FN = "_initialize_schema"
    C_FN = "_initialize_schema"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        conn = types.SimpleNamespace(execute=lambda stmt, *a: calls.append(stmt))
        saved = {}
        for _n in ("_SCHEMA_DDL", "_migrate_legacy_columns", "_migrate_remote_run_schema", "_schema_is_current"):
            if hasattr(mod, _n):
                saved[_n] = getattr(mod, _n)
        try:
            if "_SCHEMA_DDL" in saved:
                mod._SCHEMA_DDL = []
            if "_migrate_legacy_columns" in saved:
                mod._migrate_legacy_columns = lambda c: None
            if "_migrate_remote_run_schema" in saved:
                mod._migrate_remote_run_schema = lambda c: None
            if "_schema_is_current" in saved:
                mod._schema_is_current = lambda c: True
            if "_RETIRE_FROM_ROOMS" in saved:
                mod._RETIRE_FROM_ROOMS = "RETIRE {where}"
            r = self._fn(conn)
            return "calls:%d" % len(calls) if r is None else "value"
        finally:
            for _n, _v in saved.items():
                setattr(mod, _n, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
