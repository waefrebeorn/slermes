"""twin for hermes_cli/observability/shared_metrics.py:_install_id."""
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
    PY_FN = "_install_id"
    C_FN = "_install_id"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        conn = sqlite3.connect(":memory:")
        conn.row_factory = sqlite3.Row
        conn.execute("CREATE TABLE telemetry_state (key TEXT PRIMARY KEY, value TEXT)")
        owner_cls = vars(self._mod).get("SharedMetricsStore")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        a = obj._install_id(conn)
        b = obj._install_id(conn)
        return "%d:%s" % (len(a), a == b)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
