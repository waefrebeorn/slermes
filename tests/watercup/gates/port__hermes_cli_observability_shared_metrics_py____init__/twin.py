"""twin for hermes_cli/observability/shared_metrics.py:__init__."""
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
    PY_FN = "__init__"
    C_FN = "shared_metrics_store_init"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("SharedMetricsStore")
        if owner_cls is None:
            return "noclass"
        d = Path(tempfile.mkdtemp(prefix="ve-init-"))
        try:
            obj = owner_cls(database_path=d / "metrics.db", outbox_directory=d / "outbox")
            return "%s:%s:%d" % (obj.database_path.exists(), obj.outbox_directory.is_dir(), len(obj.counter_snapshot()))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
