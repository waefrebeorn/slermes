"""twin for hermes_cli/observability/shared_metrics.py:_prune_expired_history."""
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
    PY_FN = "_prune_expired_history"
    C_FN = "sm_prune_expired_history"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("SharedMetricsStore")
        if owner_cls is None:
            return "noclass"
        d = Path(tempfile.mkdtemp(prefix="ve-metrics-"))
        obj = owner_cls(database_path=d / "metrics.db", outbox_directory=d / "outbox")
        try:
            obj._prune_expired_history(now=datetime(2026, 1, 2, tzinfo=timezone.utc))
            return "%s:%d" % (obj.outbox_directory.is_dir(), len(obj.counter_snapshot()))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
