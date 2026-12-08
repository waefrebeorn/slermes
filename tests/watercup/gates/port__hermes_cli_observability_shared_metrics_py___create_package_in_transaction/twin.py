"""twin for hermes_cli/observability/shared_metrics.py:_create_package_in_transaction."""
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
    PY_FN = "_create_package_in_transaction"
    C_FN = "_create_package_in_transaction"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("SharedMetricsStore")
        if owner_cls is None:
            return "noclass"
        d = Path(tempfile.mkdtemp(prefix="ve-metrics-"))
        obj = owner_cls(database_path=d / "metrics.db", outbox_directory=d / "outbox")
        with obj._connection() as conn:
            r = obj._create_package_in_transaction(conn, datetime.now(UTC))
        return str(r)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
