"""twin for hermes_cli/observability/shared_metrics.py:_ensure_schema."""
import json
import os
import sqlite3
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/observability/shared_metrics.py"
    PY_FN = "_ensure_schema"
    C_FN = "_ensure_schema"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("SharedMetricsStore")
        if owner_cls is None:
            return "noclass"
        d = Path(tempfile.mkdtemp(prefix="ve-metrics-"))
        obj = owner_cls(database_path=d / "metrics.db", outbox_directory=d / "outbox")
        r = obj._ensure_schema()
        ver = getattr(self._mod, "_STORE_SCHEMA_VERSION", "?")
        with obj._connection() as c:
            row = c.execute("SELECT value FROM telemetry_state WHERE key = 'schema_version'").fetchone()
        return "%s:%s" % (r, row["value"] == ver)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
